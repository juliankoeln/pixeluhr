// Updates: Datei über die Webseite einspielen, oder nachts automatisch von GitHub holen.
// Wird in main.cpp nach den Zeichen-Funktionen eingebunden.
#pragma once
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include "certs.h"

// Wo die freigegebenen Versionen liegen (GitHub-Release "latest")
#ifndef GH_REPO
#define GH_REPO "juliankoeln/pixeluhr"
#endif
#define UPDATE_BASE "https://github.com/" GH_REPO "/releases/latest/download/"

#define UPDATE_HOUR 3            // nachts um 3 Uhr nachsehen (Minute hängt vom Gerät ab)
#define STABLE_MS 60000UL        // so lange muss eine neue Version laufen, dann gilt sie als gut
#define MAX_BAD_BOOTS 3          // so oft darf eine neue Version abstürzen, dann zurück zur alten

bool autoUpdate = true;
String otaStatus = "";
bool otaCheckRequested = false;
int lastCheckDay = -1;

// "1.2.3" mit "1.3.0" vergleichen: <0 älter, 0 gleich, >0 neuer
int verCmp(const char *a, const char *b) {
  int a1 = 0, a2 = 0, a3 = 0, b1 = 0, b2 = 0, b3 = 0;
  sscanf(a, "%d.%d.%d", &a1, &a2, &a3);
  sscanf(b, "%d.%d.%d", &b1, &b2, &b3);
  if (a1 != b1) return a1 - b1;
  if (a2 != b2) return a2 - b2;
  return a3 - b3;
}

// "UPDATE" und ein Balken unten
void drawProgress(int pct) {
  clearFb();
  drawStr("UPDATE", (W - strWidth("UPDATE")) / 2, 0, 0x7CC4FF);
  int n = constrain(pct, 0, 100) * W / 100;
  for (int x = 0; x < W; x++) px(x, 7, x < n ? 0x7CC4FF : 0x202020);
  show();
}

// Nach einem Update: merken, in welchem Speicherplatz die neue Version liegt
void markNewFirmware() {
  const esp_partition_t *p = esp_ota_get_boot_partition();
  prefs.begin("ota", false);
  prefs.putBool("new", true); prefs.putInt("fails", 0); prefs.putString("lbl", p ? p->label : "");
  prefs.end();
}

// Ganz am Anfang von setup(): Stürzt eine frisch eingespielte Version immer wieder ab,
// springt die Uhr zurück auf die vorherige Version (die liegt noch im zweiten Speicherplatz).
// Gezählt werden nur echte Abstürze (Panic/Watchdog), kein Neustart per Knopf, Stecker oder Einstellung.
void bootGuard() {
  prefs.begin("ota", false);
  if (!prefs.getBool("new", false)) { prefs.end(); return; }
  const esp_partition_t *run = esp_ota_get_running_partition();
  if (!run || prefs.getString("lbl", "") != run->label) {   // z. B. per USB neu geflasht: Notbremse aus
    prefs.putBool("new", false); prefs.putInt("fails", 0); prefs.end(); return;
  }
  esp_reset_reason_t r = esp_reset_reason();
  bool crash = r == ESP_RST_PANIC || r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT;
  if (!crash) { prefs.end(); return; }
  int fails = prefs.getInt("fails", 0) + 1;
  prefs.putInt("fails", fails);
  if (fails >= MAX_BAD_BOOTS) {
    prefs.putBool("new", false); prefs.putInt("fails", 0); prefs.end();
    const esp_partition_t *old = esp_ota_get_next_update_partition(NULL);
    Serial.println("Neue Version stürzt immer wieder ab, zurück zur alten");
    if (old && esp_ota_set_boot_partition(old) == ESP_OK) { delay(100); ESP.restart(); }
    return;
  }
  prefs.end();
}

// Aus loop(): nach STABLE_MS gilt die neue Version als gut
void bootOk() {
  static bool done = false;
  if (done || millis() < STABLE_MS) return;
  done = true;
  prefs.begin("ota", false);
  if (prefs.getBool("new", false)) { prefs.putBool("new", false); prefs.putInt("fails", 0); }
  prefs.end();
}

String jsonField(const String &j, const char *key) {
  String k = String("\"") + key + "\"";
  int i = j.indexOf(k); if (i < 0) return "";
  i = j.indexOf(':', i); if (i < 0) return "";
  i++; while (i < (int)j.length() && (j[i] == ' ' || j[i] == '"')) i++;
  int e = i; while (e < (int)j.length() && j[e] != '"' && j[e] != ',' && j[e] != '}') e++;
  return j.substring(i, e);
}

bool installFromUrl(const char *url, const String &md5) {
  WiFiClientSecure cli; cli.setCACert(ROOT_CAS);
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(15000);
  if (!http.begin(cli, url)) { otaStatus = "Download konnte nicht starten"; return false; }
  int code = http.GET();
  if (code != 200) { otaStatus = "Download-Fehler " + String(code); http.end(); return false; }
  int len = http.getSize();
  if (!Update.begin(len > 0 ? len : UPDATE_SIZE_UNKNOWN)) { otaStatus = "Kein Platz für das Update"; http.end(); return false; }
  if (md5.length() == 32) Update.setMD5(md5.c_str());
  WiFiClient *s = http.getStreamPtr();
  static uint8_t buf[2048];
  int got = 0; uint32_t t = millis();
  while (len < 0 || got < len) {
    size_t av = s->available();
    if (av) {
      int n = s->readBytes(buf, min(av, sizeof(buf)));
      if (Update.write(buf, n) != (size_t)n) break;
      got += n; t = millis();
      drawProgress(len > 0 ? (long)got * 100 / len : 50);
    } else {
      if (!http.connected() || millis() - t > 20000) break;
      delay(2);
    }
  }
  http.end();
  if (!Update.end(true)) { otaStatus = String("Update fehlgeschlagen: ") + Update.errorString(); return false; }
  return true;
}

// Bei GitHub nachsehen und, wenn es eine neuere Version gibt, installieren
void checkForUpdate() {
  if (WiFi.status() != WL_CONNECTED) { otaStatus = "Kein WLAN"; return; }
  otaStatus = "Suche …";
  WiFiClientSecure cli; cli.setCACert(ROOT_CAS);
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(10000);
  String body;
  if (http.begin(cli, UPDATE_BASE "version.json")) {
    int code = http.GET();
    if (code == 200) body = http.getString();
    else otaStatus = code == 404 ? "Noch keine Version freigegeben" : "GitHub nicht erreichbar (" + String(code) + ")";
    http.end();
  } else otaStatus = "GitHub nicht erreichbar";
  if (body.isEmpty()) return;

  String v = jsonField(body, "version"), md5 = jsonField(body, "md5");
  if (v.isEmpty()) { otaStatus = "Versionsdatei ungültig"; return; }
  if (verCmp(v.c_str(), FW_VERSION) <= 0) { otaStatus = "Aktuell, keine neuere Version"; return; }

  Serial.printf("Update %s -> %s\n", FW_VERSION, v.c_str());
  drawProgress(0);
  if (installFromUrl(UPDATE_BASE "pixeluhr-update.bin", md5)) {
    markNewFirmware();
    otaStatus = "Version " + v + " installiert, starte neu";
    delay(500); WiFi.disconnect(); delay(200); ESP.restart();
  }
}

// Aus loop(): nachts einmal nachsehen, oder wenn auf der Webseite gedrückt
void otaLoop(int minuteOfDevice) {
  if (otaCheckRequested) { otaCheckRequested = false; checkForUpdate(); return; }
  if (!autoUpdate) return;
  struct tm t;
  if (!getLocalTime(&t, 0) || t.tm_year < 120) return;
  if (t.tm_hour == UPDATE_HOUR && t.tm_min == minuteOfDevice && t.tm_yday != lastCheckDay) {
    lastCheckDay = t.tm_yday;
    checkForUpdate();
  }
}

// Webseite: Datei hochladen (POST /update, Feld "f")
void setupOtaRoutes() {
  server.on("/update", HTTP_POST, [] {
    bool ok = !Update.hasError() && Update.isFinished();
    server.send(ok ? 200 : 500, "text/plain", ok ? "ok" : String("Fehler: ") + Update.errorString());
    if (ok) { markNewFirmware(); delay(800); WiFi.disconnect(); delay(200); ESP.restart(); }
  }, [] {
    HTTPUpload &u = server.upload();
    if (u.status == UPLOAD_FILE_START) {
      drawProgress(0);
      Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (u.status == UPLOAD_FILE_WRITE) {
      Update.write(u.buf, u.currentSize);
      drawProgress((u.totalSize / 9000) % 100);   // Größe unbekannt: Balken läuft einfach mit
    } else if (u.status == UPLOAD_FILE_END) {
      Update.end(true);
    } else if (u.status == UPLOAD_FILE_ABORTED) {
      Update.abort();
    }
  });
  server.on("/api/update/check", HTTP_POST, [] {
    otaCheckRequested = true; otaStatus = "Suche …";
    server.send(200, "text/plain", "ok");
  });
  server.on("/api/update/auto", HTTP_POST, [] {
    autoUpdate = server.arg("on") != "0";
    prefs.begin("cfg", false); prefs.putBool("au", autoUpdate); prefs.end();
    server.send(200, "text/plain", "ok");
  });
}
