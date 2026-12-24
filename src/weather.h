// Wetter: aktuelle Temperatur von Open-Meteo (kostenlos, ohne Konto/Schlüssel).
// Den Ort sucht die Webseite (im Browser), die Uhr speichert nur Breite/Länge und Namen.
#pragma once
#include <HTTPClient.h>

bool wxOn = true;            // Temperatur zwischen den Uhrzeiten zeigen
String wxLat, wxLon, wxName; // Ort
bool wxOk = false;           // gültiger Wert vorhanden
float wxTemp = 0;
uint32_t wxAt = 0;           // wann zuletzt erfolgreich geholt
uint32_t wxNext = 15000;     // nächster Abruf (millis)
uint32_t wxShownAt = 0;      // wann zuletzt angezeigt
String wxStatus = "";

#define WX_EVERY_MS  (15UL * 60 * 1000)   // alle 15 min neu holen
#define WX_RETRY_MS  (2UL * 60 * 1000)    // nach Fehler in 2 min nochmal
#define WX_SHOW_MS   30000UL              // höchstens alle 30 s anzeigen

void wxLoad() {
  prefs.begin("cfg", true);
  wxOn = prefs.getBool("wo", true);
  wxLat = prefs.getString("wla", ""); wxLon = prefs.getString("wlo", ""); wxName = prefs.getString("wn", "");
  prefs.end();
}

// "temperature_2m": im Block "current":{...} suchen (davor steht dasselbe Feld mit der Einheit)
bool wxParse(const String &b) {
  int c = b.indexOf("\"current\":{");
  if (c < 0) return false;
  int k = b.indexOf("\"temperature_2m\":", c);
  if (k < 0) return false;
  String v = b.substring(k + 17, k + 27);
  v.trim();
  if (!v.length() || !(isdigit(v[0]) || v[0] == '-')) return false;
  wxTemp = v.toFloat();
  return true;
}

String wxGet(bool secure) {
  String url = String(secure ? "https" : "http") + "://api.open-meteo.com/v1/forecast?latitude=" + wxLat +
               "&longitude=" + wxLon + "&current=temperature_2m&timezone=auto";
  HTTPClient http; http.setTimeout(4000); http.setConnectTimeout(3000);
  String body;
  if (secure) {
    WiFiClientSecure cli; cli.setCACert(ROOT_CAS);
    if (http.begin(cli, url) && http.GET() == 200) body = http.getString();
    http.end();
  } else {
    WiFiClient cli;
    if (http.begin(cli, url) && http.GET() == 200) body = http.getString();
    http.end();
  }
  return body;
}

void wxFetch() {
  String b = wxGet(false);
  if (!wxParse(b)) b = wxGet(true);
  if (wxParse(b)) { wxOk = true; wxAt = millis(); wxStatus = ""; wxNext = millis() + WX_EVERY_MS; }
  else { wxStatus = "Wetter gerade nicht erreichbar"; wxNext = millis() + WX_RETRY_MS; if (millis() - wxAt > 2 * 3600000UL) wxOk = false; }
}

// Aus loop(): nur wenn eingeschaltet, Ort gesetzt, WLAN da und kein Spiel läuft
void wxLoop(bool busy) {
  if (!wxOn || !wxLat.length() || busy || WiFi.status() != WL_CONNECTED) return;
  if ((int32_t)(millis() - wxNext) >= 0) wxFetch();
}

String wxText() { return String((int)lroundf(wxTemp)) + "°C"; }
uint32_t wxColor() { return wxTemp <= 5 ? 0x7CC4FF : (wxTemp >= 20 ? 0xFFB02E : 0xF2F2F0); }

String wxJson() {
  return ",\"wo\":" + String(wxOn ? "true" : "false") + ",\"wn\":\"" + jsonEsc(wxName) + "\",\"wt\":" +
         (wxOk ? String(wxTemp, 1) : String("null")) + ",\"ws\":\"" + jsonEsc(wxStatus) + "\"";
}

void wxSetArgs() {   // aus /api/set (prefs ist offen)
  if (server.hasArg("wo")) { wxOn = server.arg("wo") != "0"; prefs.putBool("wo", wxOn); wxNext = millis(); }
  if (server.hasArg("wla") && server.hasArg("wlo")) {
    String la = server.arg("wla"), lo = server.arg("wlo"), n = server.arg("wn");
    if (la.length() < 12 && lo.length() < 12 && la.toFloat() != 0) {
      String clean; for (char c : n) if (c != '"' && c != '\\' && c != '<' && c != '>' && (uint8_t)c >= 0x20) clean += c;
      wxLat = la; wxLon = lo; wxName = clean.substring(0, 40);
      prefs.putString("wla", wxLat); prefs.putString("wlo", wxLon); prefs.putString("wn", wxName);
      wxOk = false; wxNext = millis();
    }
  }
}
