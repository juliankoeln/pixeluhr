// Stoppuhr und Timer: laufen auf der Uhr, die Webseite schickt nur Start/Pause/Stopp.
#pragma once

enum ToolMode : uint8_t { TL_OFF, TL_SW, TL_TM };
ToolMode tlMode = TL_OFF;
// Stoppuhr
uint32_t swStart = 0, swAcc = 0; bool swRun = false;
// Timer
uint32_t tmEnd = 0, tmLeft = 0, tmSet = 0; bool tmRun = false; uint32_t tmDoneAt = 0;

uint32_t swNow() { return swAcc + (swRun ? millis() - swStart : 0); }
uint32_t tmNow() {
  if (!tmRun) return tmLeft;
  int32_t r = (int32_t)(tmEnd - millis());
  return r > 0 ? r : 0;
}

void drawCentered(const String &s, uint32_t c) { drawStr(s, (W - strWidth(s)) / 2, 1, c); }

String fmtTime(uint32_t ms, bool tenths) {
  uint32_t s = ms / 1000, h = s / 3600, m = (s / 60) % 60, sec = s % 60;
  char b[16];
  if (h) snprintf(b, sizeof(b), "%u:%02u:%02u", (unsigned)h, (unsigned)m, (unsigned)sec);
  else if (tenths) snprintf(b, sizeof(b), "%02u:%02u.%u", (unsigned)m, (unsigned)sec, (unsigned)((ms / 100) % 10));
  else snprintf(b, sizeof(b), "%02u:%02u", (unsigned)m, (unsigned)sec);
  return b;
}

// true = Werkzeug zeigt gerade etwas an
bool toolFrame() {
  uint32_t now = millis();
  if (tlMode == TL_SW) {
    drawCentered(fmtTime(swNow(), true), swRun ? 0x4ADE80 : 0xF2F2F0);
    return true;
  }
  if (tlMode == TL_TM) {
    if (tmRun && tmNow() == 0) { tmRun = false; tmLeft = 0; tmDoneAt = now; }
    if (tmDoneAt) {                                    // abgelaufen: 30 s blinken, dann zurück zur Uhr
      if ((now / 400) % 2) drawCentered("ZEIT!", 0xFF5A5A);
      if (now - tmDoneAt > 30000) { tmDoneAt = 0; tlMode = TL_OFF; return false; }
      return true;
    }
    uint32_t left = tmNow();
    drawCentered(fmtTime(left + 999, false), tmRun ? (left < 10000 ? 0xFFB02E : 0x7CC4FF) : 0xF2F2F0);
    return true;
  }
  return false;
}

void setupToolRoutes() {
  // a = sw_go | sw_pause | sw_reset | tm_go (s = Sekunden) | tm_pause | tm_stop | off | st
  server.on("/api/tool", HTTP_POST, [] {
    String a = server.arg("a");
    uint32_t now = millis();
    if (a.startsWith("sw") || a.startsWith("tm")) { gState = G_OFF; pState = P_OFF; }
    if (a == "sw_go") { tlMode = TL_SW; if (!swRun) { swRun = true; swStart = now; } }
    else if (a == "sw_pause") { if (swRun) { swAcc += now - swStart; swRun = false; } }
    else if (a == "sw_reset") { swRun = false; swAcc = 0; tlMode = TL_SW; }
    else if (a == "tm_go") {
      uint32_t s = constrain(server.arg("s").toInt(), 0, 24 * 3600);
      tlMode = TL_TM; tmDoneAt = 0;
      if (s) { tmSet = s * 1000UL; tmLeft = tmSet; }
      if (!tmRun && tmLeft) { tmRun = true; tmEnd = now + tmLeft; }
    }
    else if (a == "tm_pause") { if (tmRun) { tmLeft = tmNow(); tmRun = false; } }
    else if (a == "tm_stop") { tmRun = false; tmLeft = 0; tmDoneAt = 0; if (tlMode == TL_TM) tlMode = TL_OFF; }
    else if (a == "off") { tlMode = TL_OFF; tmDoneAt = 0; }
    server.send(200, "application/json",
                "{\"m\":" + String((int)tlMode) + ",\"sw\":" + swNow() + ",\"sr\":" + (swRun ? 1 : 0) +
                ",\"tm\":" + tmNow() + ",\"tr\":" + (tmRun ? 1 : 0) + ",\"td\":" + (tmDoneAt ? 1 : 0) + "}");
  });
}
