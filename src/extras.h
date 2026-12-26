// Extras: Lichtwecker, Stimmungslicht, Countdown, Pixel-Bild
// Alles, was die ganze Matrix hell macht, geht durch die Strombremse in show().
#pragma once

// ---------- Lichtwecker ----------
bool alOn = false;
int alMin = 7 * 60;            // Weckzeit (Minuten seit Mitternacht)
uint8_t alDays = 0x1F;         // Bit 0 = Montag ... Bit 6 = Sonntag (Standard Mo-Fr)
int alRamp = 15;               // so viele Minuten vorher fängt es an
int alSkipDay = -1;            // an diesem Tag (tm_yday) nicht mehr wecken
uint32_t alTestStart = 0;      // Vorschau läuft seit
#define AL_HOLD_MIN 30         // nach der Weckzeit so lange hell bleiben
#define AL_TEST_MS 20000UL

// Farbverlauf: Morgenrot -> warmweiß -> Tageslicht
uint32_t sunColor(float p) {
  static const float st[][4] = {{0.0f, 255, 50, 0}, {0.3f, 255, 120, 20}, {0.6f, 255, 185, 110}, {1.0f, 255, 240, 225}};
  for (int i = 1; i < 4; i++) if (p <= st[i][0]) {
    float f = (p - st[i - 1][0]) / (st[i][0] - st[i - 1][0]);
    uint8_t r = st[i - 1][1] + f * (st[i][1] - st[i - 1][1]);
    uint8_t g = st[i - 1][2] + f * (st[i][2] - st[i - 1][2]);
    uint8_t b = st[i - 1][3] + f * (st[i][3] - st[i - 1][3]);
    return ((uint32_t)r << 16) | (g << 8) | b;
  }
  return 0xFFF0E1;
}

// -1 = Wecker gerade nicht aktiv, sonst Fortschritt 0..1 (1 = Weckzeit erreicht)
float alarmPhase() {
  if (alTestStart) {
    uint32_t d = millis() - alTestStart;
    if (d > AL_TEST_MS + 5000) { alTestStart = 0; return -1; }
    return min(1.0f, d / (float)AL_TEST_MS);
  }
  if (!alOn) return -1;
  struct tm t;
  if (!getLocalTime(&t, 0) || t.tm_year < 120) return -1;
  if (t.tm_yday == alSkipDay) return -1;
  int wd = (t.tm_wday + 6) % 7;            // 0 = Montag
  if (!(alDays & (1 << wd))) return -1;
  float now = t.tm_hour * 60 + t.tm_min + t.tm_sec / 60.0f;
  float start = alMin - alRamp;
  if (now < start || now >= alMin + AL_HOLD_MIN) return -1;
  return min(1.0f, (now - start) / alRamp);
}

bool alarmFrame() {
  float p = alarmPhase();
  if (p < 0) return false;
  uint32_t c = sunColor(p);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) fb[y][x] = c;
  struct tm t; char b[6];
  if (getLocalTime(&t, 0)) { snprintf(b, sizeof(b), "%02d:%02d", t.tm_hour, t.tm_min); drawStr(b, (W - strWidth(b)) / 2, 1, 0); }
  frameBright = (int)(255 * (0.02f + 0.98f * p * p));   // sanft anfangen
  return true;
}

// ---------- Stimmungslicht ----------
uint8_t moodMode = 0;          // 0 aus, 1 warm, 2 Kerze, 3 Regenbogen, 4 Farbwechsel, 5 eigene Farbe
uint8_t moodBright = 40;       // 5..100
uint32_t moodColor = 0xB57BFF;

uint32_t scaleC(uint32_t c, float f) {
  return ((uint32_t)(((c >> 16) & 255) * f) << 16) | ((uint32_t)(((c >> 8) & 255) * f) << 8) | (uint32_t)((c & 255) * f);
}

bool moodFrame() {
  if (!moodMode) return false;
  uint32_t t = millis();
  static float flick[W];
  for (int x = 0; x < W; x++) for (int y = 0; y < H; y++) {
    uint32_t c;
    switch (moodMode) {
      case 1: c = 0xFF9638; break;
      case 2: {
        if (y == 0) { flick[x] += ((int)(esp_random() % 21) - 10) / 100.0f; flick[x] = constrain(flick[x], 0.55f, 1.0f); }
        float f = flick[x] * (0.75f + 0.25f * y / (H - 1));   // unten heller
        c = scaleC(0xFF7814, f); break;
      }
      case 3: c = Adafruit_NeoPixel::ColorHSV((uint16_t)(x * 2048 + t * 8), 255, 255); break;
      case 4: c = Adafruit_NeoPixel::ColorHSV((uint16_t)(t * 3), 230, 255); break;
      default: c = moodColor;
    }
    fb[y][x] = c;
  }
  frameBright = moodBright * 255 / 100;
  return true;
}

// ---------- Pixel-Bild (Zeichenbrett) ----------
uint32_t drawLiveUntil = 0;    // so lange zeigt die Uhr das Bild live vom Handy
uint32_t drawBuf[H][W];
uint32_t imgBuf[H][W];
bool imgHave = false, imgShow = false;   // gespeichertes Bild / zwischendurch zeigen

bool parseImg(const String &h, uint32_t buf[H][W]) {
  if (h.length() != (size_t)W * H * 6) return false;
  for (int i = 0; i < W * H; i++) buf[i / W][i % W] = strtoul(h.substring(i * 6, i * 6 + 6).c_str(), nullptr, 16);
  return true;
}

bool drawLiveFrame() {
  if (!drawLiveUntil || (int32_t)(millis() - drawLiveUntil) > 0) { drawLiveUntil = 0; return false; }
  memcpy(fb, drawBuf, sizeof(fb));
  return true;
}

// ---------- Countdown ----------
String cdList;                 // Einträge "JJJJ-MM-TT|Name", getrennt mit ;
int cdNextIdx = 0;
uint32_t cdShownAt = 0, imgShownAt = 0;
#define CD_SHOW_MS  90000UL    // Countdown höchstens alle 90 s
#define IMG_SHOW_MS 120000UL   // Bild höchstens alle 2 min
#define IMG_HOLD_MS 5000UL

int daysUntil(int y, int m, int d) {
  struct tm t; if (!getLocalTime(&t, 0) || t.tm_year < 120) return -9999;
  struct tm a = {}; a.tm_year = y - 1900; a.tm_mon = m - 1; a.tm_mday = d; a.tm_hour = 12; a.tm_isdst = -1;
  struct tm b = {}; b.tm_year = t.tm_year; b.tm_mon = t.tm_mon; b.tm_mday = t.tm_mday; b.tm_hour = 12; b.tm_isdst = -1;
  return (int)lround(difftime(mktime(&a), mktime(&b)) / 86400.0);
}

// nächsten noch gültigen Countdown als Text, leer wenn keiner
String cdText() {
  int n = 0; String lines[3];
  int s = 0;
  while (s < (int)cdList.length() && n < 3) {
    int e = cdList.indexOf(';', s); if (e < 0) e = cdList.length();
    String l = cdList.substring(s, e); l.trim(); if (l.length() > 11) lines[n++] = l;
    s = e + 1;
  }
  for (int k = 0; k < n; k++) {
    String l = lines[(cdNextIdx + k) % n];
    int days = daysUntil(l.substring(0, 4).toInt(), l.substring(5, 7).toInt(), l.substring(8, 10).toInt());
    String name = l.substring(11);
    if (days < 0 || days == -9999) continue;
    cdNextIdx = (cdNextIdx + k + 1) % n;
    if (days == 0) return "Heute: " + name + "!";
    if (days == 1) return "Morgen: " + name + "!";
    return "Noch " + String(days) + " Tage: " + name;
  }
  return "";
}

// ---------- Laden, Einstellungen, Webseite ----------
void extrasLoad() {
  prefs.begin("cfg", true);
  alOn = prefs.getBool("al", false); alMin = prefs.getInt("at", 7 * 60); alDays = prefs.getUChar("ad", 0x1F); alRamp = prefs.getInt("ar", 15);
  moodMode = prefs.getUChar("mm", 0); moodBright = prefs.getUChar("mb", 40); moodColor = prefs.getUInt("mc", 0xB57BFF);
  cdList = prefs.getString("cd", "");
  imgShow = prefs.getBool("is", false);
  String im = prefs.getString("img", "");
  prefs.end();
  imgHave = parseImg(im, imgBuf);
}

void extrasSetArgs() {   // aus /api/set (prefs ist offen)
  if (server.hasArg("al")) { alOn = server.arg("al") != "0"; prefs.putBool("al", alOn); }
  if (server.hasArg("at")) { alMin = constrain(server.arg("at").toInt(), 0, 1439); prefs.putInt("at", alMin); alSkipDay = -1; }
  if (server.hasArg("ad")) { alDays = server.arg("ad").toInt() & 0x7F; prefs.putUChar("ad", alDays); }
  if (server.hasArg("ar")) { alRamp = constrain(server.arg("ar").toInt(), 5, 60); prefs.putInt("ar", alRamp); }
  if (server.hasArg("cd")) {
    String c = server.arg("cd"); if (c.length() > 300) c = c.substring(0, 300);
    String clean; for (char ch : c) if (ch != '"' && ch != '\\' && ch != '<' && ch != '>' && (uint8_t)ch >= 0x20) clean += ch;
    cdList = clean; prefs.putString("cd", cdList); cdShownAt = 0;
  }
  if (server.hasArg("is")) { imgShow = server.arg("is") != "0"; prefs.putBool("is", imgShow); }
}

String extrasJson() {
  return ",\"al\":" + String(alOn ? "true" : "false") + ",\"at\":" + alMin + ",\"ad\":" + alDays + ",\"ar\":" + alRamp +
         ",\"aring\":" + (alarmPhase() >= 0 ? "true" : "false") +
         ",\"mm\":" + moodMode + ",\"mb\":" + moodBright + ",\"mc\":\"" + hex6(moodColor) + "\"" +
         ",\"cd\":\"" + jsonEsc(cdList) + "\",\"is\":" + (imgShow ? "true" : "false") + ",\"ih\":" + (imgHave ? "true" : "false");
}

void setupExtrasRoutes() {
  // Wecker: a = off (heute nicht mehr) | test (20-s-Vorschau)
  server.on("/api/alarm", HTTP_POST, [] {
    String a = server.arg("a");
    if (a == "test") alTestStart = millis();
    else if (a == "off") {
      alTestStart = 0;
      struct tm t; if (getLocalTime(&t, 0)) alSkipDay = t.tm_yday;
    }
    server.send(200, "text/plain", "ok");
  });
  // Stimmungslicht: m = Modus, b = Helligkeit, c = Farbe
  server.on("/api/mood", HTTP_POST, [] {
    prefs.begin("cfg", false);
    if (server.hasArg("m")) { moodMode = constrain(server.arg("m").toInt(), 0, 5); prefs.putUChar("mm", moodMode); }
    if (server.hasArg("b")) { moodBright = constrain(server.arg("b").toInt(), 5, 100); prefs.putUChar("mb", moodBright); }
    if (server.hasArg("c")) { moodColor = parseHex(server.arg("c"), moodColor); prefs.putUInt("mc", moodColor); }
    prefs.end();
    server.send(200, "text/plain", "ok");
  });
  // Zeichenbrett: f = Bild (256 x RRGGBB) live zeigen | a = end | a = save (f mitschicken) | a = del
  server.on("/api/draw", HTTP_POST, [] {
    String a = server.arg("a");
    if (server.hasArg("f") && parseImg(server.arg("f"), drawBuf) && a != "end") drawLiveUntil = millis() + 60000;
    if (a == "end") drawLiveUntil = 0;
    else if (a == "save" && server.hasArg("f")) {
      if (parseImg(server.arg("f"), imgBuf)) {
        imgHave = true;
        prefs.begin("cfg", false); prefs.putString("img", server.arg("f")); prefs.end();
      }
    } else if (a == "del") {
      imgHave = false; prefs.begin("cfg", false); prefs.remove("img"); prefs.end();
    }
    server.send(200, "text/plain", "ok");
  });
  server.on("/api/img", HTTP_GET, [] {   // gespeichertes Bild für die Webseite
    prefs.begin("cfg", true); String im = prefs.getString("img", ""); prefs.end();
    server.send(200, "text/plain", im);
  });
}
