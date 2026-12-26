// Pixel-Uhr Firmware – einfache Version
// Einrichtung per eigenem WLAN, Heim-WLAN, pixeluhr.local, Uhrzeit aus dem Internet,
// eigener Text mit Farbe (einmal oder im Wechsel mit der Uhr), Uhrfarbe, Helligkeit,
// Einstellungsseite mit Live-Vorschau der Matrix.
// Läuft auch ohne angeschlossene Matrix (Vorschau im Browser).

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Adafruit_NeoPixel.h>
#include <time.h>
#include "font.h"
#include "web.h"
#include "qr.h"

#ifndef FW_VERSION
#define FW_VERSION   "0.0.0-dev"   // echte Nummer setzt GitHub beim Release
#endif
#define PIN_MATRIX   32      // Datenleitung zur Matrix (wie AWTRIX)
#define PIN_BOOT     0       // BOOT-Taste: 5 s halten = WLAN löschen
#define W 32
#define H 8
#define MAX_BRIGHT   120     // Obergrenze (von 255), schont das 4-A-Netzteil

// --- Matrix-Verkabelung: BTF 8x32 läuft spaltenweise im Zickzack.
// Falls das Bild später gespiegelt oder zerhackt aussieht: hier umstellen.
#define SERPENTINE_COLUMNS true
#define FLIP_X false
#define FLIP_Y false

Adafruit_NeoPixel strip(W * H, PIN_MATRIX, NEO_GRB + NEO_KHZ800);
WebServer server(80);
DNSServer dns;
Preferences prefs;

uint32_t fb[H][W];           // Bildspeicher, 0xRRGGBB
bool setupMode = false;
bool hasCreds = false;
String devId, apSsid, apPass;
String devName = "Pixel-Uhr";   // Name der Uhr, auf der Seite änderbar (z. B. "Ava")
String hostName = "pixeluhr";   // daraus: http://<hostName>.local

// "Avas Uhr" -> "avas-uhr" (nur a-z, 0-9 und Bindestrich, für die .local-Adresse)
String makeHost(const String &n) {
  String in = n; in.toLowerCase();
  in.replace("ä", "ae"); in.replace("ö", "oe"); in.replace("ü", "ue"); in.replace("ß", "ss");
  in.replace("Ä", "ae"); in.replace("Ö", "oe"); in.replace("Ü", "ue");
  String o;
  for (char c : in) {
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) o += c;
    else if (o.length() && !o.endsWith("-")) o += '-';
  }
  while (o.endsWith("-")) o.remove(o.length() - 1);
  if (o.length() > 24) o = o.substring(0, 24);
  return o.isEmpty() ? String("pixeluhr") : o;
}

void applyName() {
  hostName = makeHost(devName);
  // Ohne Namen: Pixel-Uhr-<Kennung>, damit mehrere neue Uhren unterscheidbar sind.
  // Mit eigenem Namen: genau dieser Name, z. B. "Ava-1234".
  apSsid = devName == "Pixel-Uhr" ? devName + "-" + devId : devName;
  apPass = apSsid; apPass.toLowerCase();   // Passwort = WLAN-Name klein geschrieben, z. B. ava-1234
  while (apPass.length() < 8) apPass += "0";   // WLAN-Passwörter brauchen mindestens 8 Zeichen
}
int brightness = 40;         // Prozent
// Nachtmodus: zwischen nightStart und nightEnd (Minuten ab Mitternacht) gilt nightBright
bool nightOn = true;
int nightStart = 22 * 60, nightEnd = 7 * 60, nightBright = 10;
bool forceDay = false;       // z. B. während eines Spiels

bool isNight() {
  if (!nightOn || forceDay) return false;
  static uint32_t last = 0; static bool cached = false;
  if (millis() - last < 1000 && last) return cached;
  last = millis();
  struct tm t;
  if (!getLocalTime(&t, 0) || t.tm_year < 120) return cached = false;
  int m = t.tm_hour * 60 + t.tm_min;
  cached = nightStart <= nightEnd ? (m >= nightStart && m < nightEnd) : (m >= nightStart || m < nightEnd);
  return cached;
}

// Laufende Anzeige (Text oder Statusmeldung)
uint16_t msgGlyphs[160];
size_t msgLen = 0;
uint32_t msgColor = 0xFFB02E;
int msgX = W, msgPasses = 0;
uint32_t lastScroll = 0, msgStart = 0;

// Eigener Text (bleibt nach Neustart erhalten)
String myText = "";
uint32_t myColor = 0xFFB02E;
bool myRepeat = true;          // true = immer wieder im Wechsel mit der Uhr
uint32_t clockColor = 0xF2F2F0;
#define CLOCK_SECONDS 10       // so lange steht die Uhr, bevor der Text wieder kommt
#define STATIC_SECONDS 5       // so lange steht ein kurzer Text, der ganz auf die Matrix passt
uint32_t clockSince = 0;

// Übergänge zwischen Uhr und Text (wie bei AWTRIX)
enum Trans : uint8_t { T_NONE, T_SLIDE_UP, T_SLIDE_LEFT, T_FADE, T_WIPE, T_RANDOM };
uint8_t transSetting = T_SLIDE_UP;
#define TRANS_MS 450           // Dauer eines Übergangs
#define HOLD_MS 1200           // so lange steht ein langer Text am Anfang, bevor er losläuft
uint32_t shownFb[H][W];        // zuletzt angezeigtes Bild
uint32_t prevFb[H][W];         // Bild vor dem Übergang
uint32_t transStart = 0;
uint8_t transNow = T_NONE;
uint32_t msgHoldUntil = 0;

// ---------- Zeichnen ----------
void clearFb() { memset(fb, 0, sizeof(fb)); }
void px(int x, int y, uint32_t c) { if (x >= 0 && x < W && y >= 0 && y < H) fb[y][x] = c; }

int drawGlyph(const Glyph *g, int x, int y, uint32_t c) {
  for (int r = 0; r < 5; r++)
    for (int k = 0; k < g->w; k++)
      if (g->bits[r * g->w + k] == '1') px(x + k, y + r, c);
  return g->w + 1;
}
int textWidth(const uint16_t *t, size_t n) {
  int w = 0; for (size_t i = 0; i < n; i++) w += findGlyph(t[i])->w + 1; return w ? w - 1 : 0;
}
void drawText(const uint16_t *t, size_t n, int x, int y, uint32_t c) {
  for (size_t i = 0; i < n; i++) x += drawGlyph(findGlyph(t[i]), x, y, c);
}
void drawStr(const String &s, int x, int y, uint32_t c) {
  uint16_t buf[40]; size_t n = decodeUtf8(s, buf, 40); drawText(buf, n, x, y, c);
}
int strWidth(const String &s) { uint16_t buf[40]; size_t n = decodeUtf8(s, buf, 40); return textWidth(buf, n); }

bool rotate180 = false;   // Einstellung: Bild auf den Kopf drehen (Matrix andersherum eingebaut)
uint16_t ledIndex(int x, int y) {
  if (FLIP_X != rotate180) x = W - 1 - x;
  if (FLIP_Y != rotate180) y = H - 1 - y;
  if (SERPENTINE_COLUMNS) return (x % 2 == 0) ? x * H + y : x * H + (H - 1 - y);
  return y * W + x;
}
int frameBright = -1;   // 0..255: eigene Helligkeit für dieses Bild (Wecker, Stimmungslicht), -1 = normal
int powerMa = 1800;     // Strombremse: so viel dürfen die LEDs höchstens ziehen (USB-Netzteil 2 A)
void show() {
  uint32_t sum = 0;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      uint32_t c = fb[y][x];
      strip.setPixelColor(ledIndex(x, y), (c >> 16) & 255, (c >> 8) & 255, c & 255);
      sum += ((c >> 16) & 255) + ((c >> 8) & 255) + (c & 255);
    }
  int b = frameBright >= 0 ? frameBright : map(isNight() ? nightBright : brightness, 0, 100, 0, MAX_BRIGHT);
  // Strombremse: jede LED-Farbe zieht bei voller Helligkeit etwa 20 mA
  if (sum) {
    uint64_t ma = (uint64_t)sum * b * 20 / (255ULL * 255ULL);
    if (ma > (uint64_t)powerMa) b = (int)((uint64_t)powerMa * 255ULL * 255ULL / (20ULL * sum));
  }
  strip.setBrightness(constrain(b, 0, 255));
  strip.show();
}

// ---------- Anzeigen ----------
void drawClock() {
  struct tm t;
  bool ok = getLocalTime(&t, 0) && t.tm_year > 120;
  char buf[6];
  if (ok) snprintf(buf, sizeof(buf), "%02d:%02d", t.tm_hour, t.tm_min);
  else strcpy(buf, "--:--");
  bool colon = !ok || (millis() / 1000) % 2 == 0;
  String s(buf);
  if (!colon) s.setCharAt(2, ' ');
  int w = strWidth(String(buf));
  int x = (W - w) / 2;
  // Doppelpunkt ist 1 breit, Leerzeichen 3 -> beim Blinken Position halten
  if (!colon) {
    drawStr(s.substring(0, 2), x, 1, clockColor);
    drawStr(s.substring(3), x + strWidth(s.substring(0, 2)) + 3, 1, clockColor);
  } else drawStr(s, x, 1, clockColor);
  // Wochentagsleiste unten (Mo..So), heute hell
  int today = ok ? (t.tm_wday + 6) % 7 : -1;
  for (int d = 0; d < 7; d++)
    for (int k = 0; k < 3; k++) px(2 + d * 4 + k, 7, d == today ? 0xFFB02E : 0x303030);
}

// Passt der Text ganz auf die Matrix, steht er still in der Mitte, sonst läuft er durch.
void drawScroll() {
  int tw = textWidth(msgGlyphs, msgLen);
  if (tw <= W) {
    drawText(msgGlyphs, msgLen, (W - tw) / 2, 1, msgColor);
    if (millis() - msgStart > STATIC_SECONDS * 1000UL) { msgStart = millis(); msgPasses--; }
    return;
  }
  drawText(msgGlyphs, msgLen, msgX, 1, msgColor);
  if (millis() < msgHoldUntil) return;
  if (millis() - lastScroll > 45) {
    lastScroll = millis();
    if (--msgX < -tw) { msgX = W; msgPasses--; }
  }
}

void setMessage(const String &t, uint32_t c, int passes) {
  msgLen = decodeUtf8(t, msgGlyphs, 160);
  msgColor = c; msgX = W; msgPasses = passes; msgStart = millis(); msgHoldUntil = 0;
  // Mit Übergang: langer Text steht erst am linken Rand und läuft dann los
  if (transSetting != T_NONE && !setupMode) { msgX = 0; msgHoldUntil = millis() + TRANS_MS + HOLD_MS; }
}

void startTransition() {
  if (transSetting == T_NONE || setupMode) { transNow = T_NONE; return; }
  memcpy(prevFb, shownFb, sizeof(prevFb));
  transNow = transSetting == T_RANDOM ? random(T_SLIDE_UP, T_RANDOM) : transSetting;
  transStart = millis();
}

uint32_t blend(uint32_t a, uint32_t b, int t256) {
  uint32_t o = 0;
  for (int sh = 0; sh <= 16; sh += 8) {
    int ca = (a >> sh) & 255, cb = (b >> sh) & 255;
    o |= (uint32_t)((ca * (256 - t256) + cb * t256) >> 8) << sh;
  }
  return o;
}

// Mischt das alte Bild (prevFb) und das neue (fb) je nach Fortschritt
void applyTransition() {
  if (transNow == T_NONE) return;
  uint32_t el = millis() - transStart;
  if (el >= TRANS_MS) { transNow = T_NONE; return; }
  int t256 = el * 256 / TRANS_MS;
  t256 = t256 < 128 ? t256 * t256 / 128 : 256 - (256 - t256) * (256 - t256) / 128;   // sanft an- und auslaufen
  static uint32_t out[H][W];
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      uint32_t c = 0;
      switch (transNow) {
        case T_SLIDE_UP: { int off = t256 * H / 256; int yy = y + off; c = yy < H ? prevFb[yy][x] : fb[yy - H][x]; break; }
        case T_SLIDE_LEFT: { int off = t256 * W / 256; int xx = x + off; c = xx < W ? prevFb[y][xx] : fb[y][xx - W]; break; }
        case T_FADE: c = blend(prevFb[y][x], fb[y][x], t256); break;
        case T_WIPE: { int edge = t256 * (W + 2) / 256; c = x < edge - 1 ? fb[y][x] : x == edge - 1 ? 0x7CC4FF : prevFb[y][x]; break; }
      }
      out[y][x] = c;
    }
  memcpy(fb, out, sizeof(out));
}

void loadText() {
  prefs.begin("cfg", true);
  myText = prefs.getString("t", "");
  myColor = prefs.getUInt("tc", 0xFFB02E);
  myRepeat = prefs.getBool("tr", true);
  clockColor = prefs.getUInt("cc", 0xF2F2F0);
  prefs.end();
}

String hex6(uint32_t c) { char b[7]; snprintf(b, sizeof(b), "%06X", (unsigned)(c & 0xFFFFFF)); return b; }
uint32_t parseHex(const String &s, uint32_t def) {
  String h = s; h.replace("#", "");
  if (h.length() != 6) return def;
  return strtoul(h.c_str(), nullptr, 16);
}

#include "ota.h"
#include "game.h"
#include "pong.h"
#include "tools.h"

// ---------- WLAN ----------
// Warum die letzte WLAN-Verbindung scheiterte (für Matrix und Einrichtungsseite)
volatile uint8_t lastDiscReason = 0;
String wifiFailText = "";
uint8_t failReason = 0;
String reasonText(uint8_t r) {
  switch (r) {
    case 0: return "";
    case 202: return "Passwort falsch";
    case 2: return "Anmeldung abgelaufen (Router?)";
    case 15: case 204: return "Anmeldung abgebrochen (Passwort? Empfang?)";
    case 201: return "WLAN nicht gefunden (2,4 GHz? Name richtig?)";
    case 203: return "WLAN lehnt die Uhr ab";
    case 200: case 205: return "Signal zu schwach";
    default: return "Fehler " + String(r);
  }
}

void startSetupMode() {
  setupMode = true;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apSsid.c_str(), apPass.c_str());
  dns.start(53, "*", WiFi.softAPIP());   // jede Adresse -> Uhr (Einrichtungsseite geht von selbst auf)
  // Matrix zeigt, wie das Einrichtungs-WLAN heißt
  String m = devName == "Pixel-Uhr" ? "SETUP " + devId : apSsid;
  if (wifiFailText.length()) m = "WLAN FEHLER: " + (failReason ? reasonText(failReason) : String("keine Antwort")) + "  " + m;
  setMessage(m, 0xFFB02E, 1000000);
  Serial.printf("Einrichtungs-WLAN: %s  Passwort: %s  Seite: http://%s\n",
                apSsid.c_str(), apPass.c_str(), WiFi.softAPIP().toString().c_str());
}

bool connectHome() {
  prefs.begin("wifi", true);
  String ssid = prefs.getString("ssid", ""), pw = prefs.getString("pw", "");
  prefs.end();
  hasCreds = !ssid.isEmpty();
  if (!hasCreds) return false;
  WiFi.persistent(false);               // WLAN-Daten nicht zusätzlich im Chip speichern (sonst verbindet er beim Start doppelt)
  WiFi.setAutoReconnect(true);
  WiFi.setHostname(hostName.c_str());   // muss vor WiFi.mode stehen, sonst wird der Name ignoriert
  WiFi.mode(WIFI_STA);
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);          // bei mehreren Access Points mit gleichem Namen:
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);     // den mit dem besten Empfang nehmen, nicht den erstbesten
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
    lastDiscReason = info.wifi_sta_disconnected.reason;
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.begin(ssid.c_str(), pw.c_str());
  Serial.printf("Verbinde mit %s", ssid.c_str());
  setMessage("WLAN", 0x7CC4FF, 1000000);
  uint32_t t0 = millis();
  bool retried = false;
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 60000) {
    clearFb(); drawScroll(); show(); delay(20);
    // nach 20 s ohne Verbindung einmal ganz neu ansetzen (hilft, wenn der Router
    // die Uhr nach einem schnellen Neustart, z. B. nach einem Update, noch nicht wieder annimmt)
    if (!retried && millis() - t0 > 20000) { retried = true; WiFi.disconnect(); delay(300); WiFi.begin(ssid.c_str(), pw.c_str()); }
    if (millis() % 1000 < 20) Serial.print('.');
  }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    failReason = lastDiscReason;
    wifiFailText = "„" + ssid + "“: " + (lastDiscReason ? reasonText(lastDiscReason) : String("keine Antwort"));
    Serial.printf("WLAN-Verbindung gescheitert, Grund %u: %s\n", lastDiscReason, wifiFailText.c_str());
    return false;
  }
  msgPasses = 0;
  WiFi.setSleep(false);   // kein WLAN-Stromsparen: Tipps (z. B. im Spiel) kommen sofort an
  Serial.printf("Verbunden, IP %s\n", WiFi.localIP().toString().c_str());
  return true;
}

// ---------- Webserver ----------
String page(const char *tpl) {
  String s(tpl);
  s.replace("%ID%", devId); s.replace("%VER%", FW_VERSION);
  s.replace("%NAME%", devName); s.replace("%HOST%", hostName);
  String fail = wifiFailText; fail.replace("<", ""); fail.replace(">", "");
  s.replace("%FAIL%", fail.length() ? "<div class=\"card\" style=\"background:#3a1d1d\"><b>Verbindung hat nicht geklappt</b><p>" + fail + "</p></div>" : "");
  return s;
}
String jsonEsc(const String &in) {
  String o; for (char c : in) { if (c == '"' || c == '\\') o += '\\'; if ((uint8_t)c >= 0x20) o += c; } return o;
}

#include "weather.h"
#include "extras.h"

// Bestenliste: die Webseite verwaltet sie, die Uhr hebt sie nur auf (damit alle Handys dieselbe sehen)
void setupBoardRoutes() {
  server.on("/api/board", HTTP_GET, [] {
    prefs.begin("cfg", true); String b = prefs.getString("bd", "{}"); prefs.end();
    server.send(200, "application/json", b);
  });
  server.on("/api/board", HTTP_POST, [] {
    String b = server.arg("b");
    if (b.length() > 1800 || !b.startsWith("{")) { server.send(400, "text/plain", "zu lang"); return; }
    prefs.begin("cfg", false); prefs.putString("bd", b); prefs.end();
    server.send(200, "text/plain", "ok");
  });
}

void setupRoutes() {
  setupBoardRoutes();
  setupExtrasRoutes();
  server.on("/qr.js", [] { server.sendHeader("Cache-Control", "max-age=604800"); server.send(200, "application/javascript", QR_JS); });
  server.on("/style.css", [] { server.sendHeader("Cache-Control", "max-age=86400"); server.send(200, "text/css", CSS); });

  server.on("/", [] {
    if (setupMode) server.send(200, "text/html", page(SETUP_HTML));
    else server.send(200, "text/html", page(MAIN_HTML));
  });

  // --- Einrichtung ---
  server.on("/api/scan", [] {
    int n = WiFi.scanNetworks();
    String j = "[";
    for (int i = 0; i < n; i++) {
      if (WiFi.SSID(i).isEmpty()) continue;
      if (j.length() > 1) j += ',';
      j += "{\"s\":\"" + jsonEsc(WiFi.SSID(i)) + "\",\"r\":" + WiFi.RSSI(i) +
           ",\"o\":" + (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true" : "false") + "}";
    }
    j += "]";
    WiFi.scanDelete();
    server.send(200, "application/json", j);
  });
  server.on("/save", HTTP_POST, [] {
    String ssid = server.arg("ssid"), pw = server.arg("pw");
    prefs.begin("wifi", false); prefs.putString("ssid", ssid); prefs.putString("pw", pw); prefs.end();
    String s(SAVED_HTML); s.replace("%SSID%", ssid); s.replace("%HOST%", hostName);
    server.send(200, "text/html", s);
    delay(1500); ESP.restart();
  });

  // --- Betrieb ---
  server.on("/api/frame", [] {
    static char hex[W * H * 6 + 1];
    char *p = hex;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { sprintf(p, "%06X", (unsigned)(fb[y][x] & 0xFFFFFF)); p += 6; }
    server.send(200, "text/plain", hex);
  });
  server.on("/api/info", [] {
    String j = "{\"ssid\":\"" + jsonEsc(WiFi.SSID()) + "\",\"rssi\":" + WiFi.RSSI() +
               ",\"ip\":\"" + WiFi.localIP().toString() + "\",\"ver\":\"" FW_VERSION "\",\"b\":" + brightness +
               ",\"t\":\"" + jsonEsc(myText) + "\",\"tc\":\"" + hex6(myColor) + "\",\"tr\":" + (myRepeat ? "true" : "false") +
               ",\"cc\":\"" + hex6(clockColor) + "\",\"tx\":" + transSetting + ",\"nm\":\"" + jsonEsc(devName) + "\",\"host\":\"" + hostName + "\"" + ",\"hs\":" + gHigh + ",\"nt\":" + (nightOn ? "true" : "false") + ",\"ns\":" + nightStart +
               ",\"ne\":" + nightEnd + ",\"nb\":" + nightBright + ",\"night\":" + (isNight() ? "true" : "false") + ",\"au\":" + (autoUpdate ? "true" : "false") +
               ",\"os\":\"" + jsonEsc(otaStatus) + "\"" + wxJson() + extrasJson() + ",\"pwa\":" + (powerMa > 2000 ? 4 : 2) + ",\"rot\":" + (rotate180 ? "true" : "false") + "}";
    server.send(200, "application/json", j);
  });
  server.on("/api/set", HTTP_POST, [] {
    prefs.begin("cfg", false);
    if (server.hasArg("b")) { brightness = constrain(server.arg("b").toInt(), 5, 100); prefs.putInt("b", brightness); }
    if (server.hasArg("nm")) {
      String n = server.arg("nm"); n.trim();
      String clean;
      for (char c : n) if (c != '"' && c != '\\' && c != '<' && c != '>' && (uint8_t)c >= 0x20) clean += c;
      if (clean.length() >= 3 && clean.length() <= 20 && clean != devName) {
        devName = clean; prefs.putString("nm", devName); applyName();
        prefs.end();
        server.send(200, "text/plain", hostName);
        delay(800); ESP.restart();
        return;
      }
    }
    if (server.hasArg("nt")) { nightOn = server.arg("nt") != "0"; prefs.putBool("nt", nightOn); }
    if (server.hasArg("ns")) { nightStart = constrain(server.arg("ns").toInt(), 0, 1439); prefs.putInt("ns", nightStart); }
    if (server.hasArg("ne")) { nightEnd = constrain(server.arg("ne").toInt(), 0, 1439); prefs.putInt("ne", nightEnd); }
    if (server.hasArg("nb")) { nightBright = constrain(server.arg("nb").toInt(), 0, 100); prefs.putInt("nb", nightBright); }
    if (server.hasArg("tx")) { transSetting = constrain(server.arg("tx").toInt(), 0, (int)T_RANDOM); prefs.putUChar("tx", transSetting); }
    if (server.hasArg("cc")) { clockColor = parseHex(server.arg("cc"), clockColor); prefs.putUInt("cc", clockColor); }
    wxSetArgs();
    extrasSetArgs();
    if (server.hasArg("pwa")) { powerMa = server.arg("pwa") == "4" ? 3500 : 1800; prefs.putUChar("pwa", powerMa > 2000 ? 4 : 2); }
    if (server.hasArg("rot")) { rotate180 = server.arg("rot") != "0"; prefs.putBool("rot", rotate180); }
    prefs.end();
    server.send(200, "text/plain", "ok");
  });
  // Eigener Text: t = Text (leer = löschen), c = Farbe RRGGBB, r = 1 immer wieder / 0 nur einmal
  server.on("/api/text", HTTP_POST, [] {
    String t = server.arg("t"); t.trim();
    if (t.length() > 150) t = t.substring(0, 150);
    uint32_t c = parseHex(server.arg("c"), myColor);
    bool r = server.arg("r") != "0";
    if (r || t.isEmpty()) {            // dauerhaften Text speichern bzw. löschen
      myText = t; myColor = c; myRepeat = true;
      prefs.begin("cfg", false); prefs.putString("t", myText); prefs.putUInt("tc", myColor); prefs.putBool("tr", true); prefs.end();
    }
    if (t.length()) setMessage(t, c, 1); else msgPasses = 0;
    clockSince = millis();
    server.send(200, "text/plain", "ok");
  });
  // Kurz-Nachricht von außen (z. B. später Home Assistant), läuft 2x durch, ändert den gespeicherten Text nicht
  server.on("/api/msg", HTTP_POST, [] {
    String t = server.arg("t");
    if (t.length()) setMessage(t, parseHex(server.arg("c"), 0xFFB02E), 2);
    server.send(200, "text/plain", "ok");
  });
  // Werkseinstellungen: alles löschen (Text, Farben, Rekorde, Bestenliste, Wetter, WLAN), nur der Name bleibt
  server.on("/api/factory", HTTP_POST, [] {
    server.send(200, "text/plain", "ok");
    prefs.begin("cfg", false); String n = prefs.getString("nm", ""); prefs.clear(); if (n.length()) prefs.putString("nm", n); prefs.end();
    prefs.begin("wifi", false); prefs.clear(); prefs.end();
    delay(500); ESP.restart();
  });
  server.on("/api/reset", HTTP_POST, [] {
    server.send(200, "text/plain", "ok");
    prefs.begin("wifi", false); prefs.clear(); prefs.end();
    delay(500); ESP.restart();
  });

  setupOtaRoutes();
  setupGameRoutes();
  setupPongRoutes();
  setupToolRoutes();

  // Alles andere: im Einrichtungsmodus zur Einrichtungsseite umleiten (Captive Portal)
  server.onNotFound([] {
    if (setupMode) {
      server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
      server.send(302, "text/plain", "");
    } else server.send(404, "text/plain", "Nicht gefunden");
  });
}

// ---------- BOOT-Taste ----------
void checkResetButton() {
  static uint32_t down = 0;
  if (digitalRead(PIN_BOOT) == LOW) {
    if (!down) down = millis();
    if (millis() - down > 5000) {
      Serial.println("WLAN-Daten gelöscht");
      prefs.begin("wifi", false); prefs.clear(); prefs.end();
      delay(200); ESP.restart();
    }
  } else down = 0;
}

void setup() {
  Serial.begin(115200);
  bootGuard();
  pinMode(PIN_BOOT, INPUT_PULLUP);
  strip.begin(); clearFb(); show();

  uint64_t mac = ESP.getEfuseMac();
  // Kennung nur aus Ziffern (Buchstaben wie "800B" lesen sich auf der Matrix falsch)
  char id[5]; snprintf(id, sizeof(id), "%04u", (unsigned)(((mac >> 24) & 0xFFFFFF) % 10000));
  devId = id;
  prefs.begin("cfg", true); devName = prefs.getString("nm", "Pixel-Uhr"); prefs.end();
  applyName();

  prefs.begin("cfg", true); brightness = prefs.getInt("b", 40); autoUpdate = prefs.getBool("au", true);
  transSetting = prefs.getUChar("tx", T_SLIDE_UP);
  nightOn = prefs.getBool("nt", true); nightStart = prefs.getInt("ns", 22 * 60);
  nightEnd = prefs.getInt("ne", 7 * 60); nightBright = prefs.getInt("nb", 10);
  prefs.end();
  loadText();
  gameLoadHigh();
  wxLoad();
  extrasLoad();
  prefs.begin("cfg", true); powerMa = prefs.getUChar("pwa", 2) == 4 ? 3500 : 1800; prefs.end();
  prefs.begin("cfg", true); rotate180 = prefs.getBool("rot", false); prefs.end();
  Serial.printf("\nPixel-Uhr %s, Gerät %s\n", FW_VERSION, devId.c_str());

  if (!connectHome()) startSetupMode();
  else {
    configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "de.pool.ntp.org", "pool.ntp.org");
    if (MDNS.begin(hostName.c_str())) MDNS.addService("http", "tcp", 80);
  }
  setupRoutes();
  server.begin();
}

void loop() {
  if (setupMode) dns.processNextRequest();
  server.handleClient();
  checkResetButton();
  bootOk();
  if (!setupMode) otaLoop((uint8_t)(ESP.getEfuseMac() >> 40) % 60);   // jede Uhr fragt zu einer anderen Minute
  if (!setupMode) wxLoop(gState != G_OFF || pState != P_OFF || tlMode != TL_OFF || msgPasses > 0);

  // WLAN weg? Nach 60 s wieder Einrichtungs-WLAN aufmachen
  static uint32_t lost = 0;
  if (!setupMode) {
    if (WiFi.status() != WL_CONNECTED) { if (!lost) lost = millis(); if (millis() - lost > 60000) ESP.restart(); }
    else lost = 0;
  } else if (hasCreds) {
    // Einrichtungs-WLAN ist offen, aber es gibt gespeicherte Daten (z. B. Router war kurz weg):
    // alle 60 s im Hintergrund das Heim-WLAN versuchen. Klappt es, neu starten.
    static uint32_t lastTry = 0;
    if (WiFi.status() == WL_CONNECTED) { delay(300); ESP.restart(); }
    // nur suchen, wenn gerade kein Handy mit dem Einrichtungs-WLAN verbunden ist
    // (die Suche wechselt den Funkkanal und würde das Handy rauswerfen)
    if (WiFi.softAPgetStationNum() > 0) lastTry = millis();
    if (millis() - lastTry > 60000) {
      lastTry = millis();
      prefs.begin("wifi", true); String s = prefs.getString("ssid", ""), p = prefs.getString("pw", ""); prefs.end();
      if (s.length()) WiFi.begin(s.c_str(), p.c_str());
    }
  }

  static uint32_t lastFrame = 0;
  if (millis() - lastFrame >= 20) {
    lastFrame = millis();
    clearFb();
    frameBright = -1;
    if (!setupMode && alarmFrame()) {               // Lichtwecker geht vor allem anderen
      memcpy(shownFb, fb, sizeof(fb));
      show();
      return;
    }
    forceDay = gState != G_OFF || pState != P_OFF || tlMode != TL_OFF;   // beim Spielen normale Helligkeit, auch nachts
    if (gState != G_OFF || pState != P_OFF) {        // Spiel läuft: nur das Spiel zeigen
      if (gState != G_OFF) gameFrame(); else pongFrame();
      memcpy(shownFb, fb, sizeof(fb));
      show();
      return;
    }
    if ((tlMode != TL_OFF && toolFrame()) || drawLiveFrame() || moodFrame()) {   // Stoppuhr/Timer, Zeichnen, Stimmungslicht
      memcpy(shownFb, fb, sizeof(fb));
      show();
      return;
    }
    static bool wasMsg = false;
    static uint32_t imgUntil = 0;
    bool imgNow = imgUntil && (int32_t)(imgUntil - millis()) > 0;
    if (!imgNow) imgUntil = 0;
    bool isMsg = msgPasses > 0 || imgNow;
    if (isMsg != wasMsg) { startTransition(); wasMsg = isMsg; }
    if (imgNow) { memcpy(fb, imgBuf, sizeof(fb)); clockSince = millis(); }
    else if (isMsg) { drawScroll(); clockSince = millis(); }
    else {
      drawClock();
      // Gespeicherter Text kommt alle CLOCK_SECONDS wieder (nicht im Einrichtungsmodus)
      // dazwischen höchstens alle 30 s die Temperatur
      if (!setupMode && millis() - clockSince > CLOCK_SECONDS * 1000UL) {
        String cd;
        if (wxOn && wxOk && millis() - wxShownAt > WX_SHOW_MS) { wxShownAt = millis(); setMessage(wxText(), wxColor(), 1); }
        else if (cdList.length() && millis() - cdShownAt > CD_SHOW_MS && ((cdShownAt = millis()), (cd = cdText()).length())) { cdShownAt = millis(); setMessage(cd, 0xFF7EB6, 1); }
        else if (imgShow && imgHave && millis() - imgShownAt > IMG_SHOW_MS) { imgShownAt = millis(); imgUntil = millis() + IMG_HOLD_MS; }
        else if (myRepeat && myText.length()) setMessage(myText, myColor, 1);
      }
    }
    applyTransition();
    memcpy(shownFb, fb, sizeof(fb));
    show();
  }
}
