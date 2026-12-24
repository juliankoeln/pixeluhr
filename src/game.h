// Spiel "Pixel-Läufer": Eine Figur läuft, Hindernisse kommen von rechts, Springen per Handy.
// Wird in main.cpp nach den Zeichen-Funktionen eingebunden.
#pragma once

#define G_PLAYER_X 4          // Spalte der Figur
#define G_GRAVITY 0.05f       // pro Bild (20 ms)
#define G_JUMP 0.62f          // Absprung-Geschwindigkeit -> ca. 3,8 Pixel hoch, 0,5 s in der Luft
#define G_IDLE_MS 15000UL     // ohne Tipp so lange warten, dann zurück zur Uhr
#define G_MAX_OBS 6

void pongStopFromRunner();
enum GState : uint8_t { G_OFF, G_READY, G_RUN, G_OVER };
GState gState = G_OFF;
float gY = 0, gV = 0;         // Höhe über dem Boden (Pixel) und Geschwindigkeit
float gSpeed = 0;             // Pixel pro Bild
float gScroll = 0;            // Teil-Pixel für die Bewegung
int gScore = 0, gHigh = 0;
bool gNewHigh = false;
uint32_t gStateSince = 0, gLastInput = 0;
struct Obs { int x; uint8_t w, h; bool counted; };
Obs gObs[G_MAX_OBS];
int gObsN = 0, gNextGap = 0;

void gameLoadHigh() { prefs.begin("cfg", true); gHigh = prefs.getInt("hs", 0); prefs.end(); }

void gameReset() {
  gY = 0; gV = 0; gSpeed = 0.28f; gScroll = 0; gScore = 0; gNewHigh = false;
  gObsN = 0; gNextGap = 14;
}

// Abstand bis zum nächsten Hindernis: immer weit genug, dass ein Sprung reicht
int gameGap() {
  float airFrames = 2 * G_JUMP / G_GRAVITY;
  int minGap = (int)(airFrames * gSpeed) + 4;
  return minGap + (int)(esp_random() % 12);
}

void gameSpawn() {
  if (gObsN >= G_MAX_OBS) return;
  Obs o; o.x = W; o.counted = false;
  uint32_t r = esp_random() % 10;
  o.w = r < 6 ? 1 : 2;
  o.h = 1 + esp_random() % (gScore < 5 ? 2 : 3);   // am Anfang nur niedrige
  gObs[gObsN++] = o;
}

void gameStep() {
  // Figur
  if (gY > 0 || gV > 0) { gY += gV; gV -= G_GRAVITY; if (gY <= 0) { gY = 0; gV = 0; } }
  // Welt bewegen
  gScroll += gSpeed;
  while (gScroll >= 1) {
    gScroll -= 1;
    for (int i = 0; i < gObsN; i++) gObs[i].x--;
    if (gObsN && gObs[0].x + gObs[0].w < 0) { for (int i = 1; i < gObsN; i++) gObs[i - 1] = gObs[i]; gObsN--; }
    if (--gNextGap <= 0) { gameSpawn(); gNextGap = gameGap(); }
  }
  // Punkte, schneller werden
  for (int i = 0; i < gObsN; i++)
    if (!gObs[i].counted && gObs[i].x + gObs[i].w <= G_PLAYER_X) {
      gObs[i].counted = true; gScore++;
      gSpeed = min(0.75f, gSpeed + 0.012f);
    }
  // Zusammenstoß: Figur ist 2 breit, 3 hoch, steht auf Zeile 6
  int pBottom = 6 - (int)(gY + 0.5f), pTop = pBottom - 2;
  for (int i = 0; i < gObsN; i++) {
    int oTop = 7 - gObs[i].h;
    bool xHit = gObs[i].x <= G_PLAYER_X + 1 && gObs[i].x + gObs[i].w - 1 >= G_PLAYER_X;
    if (xHit && pBottom >= oTop) {
      gState = G_OVER; gStateSince = millis();
      if (gScore > gHigh) {
        gHigh = gScore; gNewHigh = true;
        prefs.begin("cfg", false); prefs.putInt("hs", gHigh); prefs.end();
      }
      return;
    }
    (void)pTop;
  }
}

void gameDrawScene(bool hit) {
  for (int x = 0; x < W; x++) px(x, 7, 0x2A3A1A);                         // Boden
  for (int i = 0; i < gObsN; i++)
    for (int k = 0; k < gObs[i].w; k++)
      for (int h = 1; h <= gObs[i].h; h++) px(gObs[i].x + k, 7 - h, 0x4ADE80);   // Hindernisse
  int b = 6 - (int)(gY + 0.5f);
  uint32_t c = hit ? ((millis() / 150) % 2 ? 0xFF5A5A : 0x400000) : 0xFFB02E;
  // Figur: Kopf oben, Beine laufen abwechselnd
  px(G_PLAYER_X, b - 2, c); px(G_PLAYER_X + 1, b - 2, c);
  px(G_PLAYER_X, b - 1, c); px(G_PLAYER_X + 1, b - 1, c);
  bool step = gY == 0 && (millis() / 120) % 2;
  if (gY > 0) { px(G_PLAYER_X, b, c); px(G_PLAYER_X + 1, b, c); }
  else px(step ? G_PLAYER_X : G_PLAYER_X + 1, b, c);
}

void gameFrame() {
  uint32_t now = millis();
  switch (gState) {
    case G_READY: {
      gameDrawScene(false);
      if ((now / 500) % 2) drawStr("TIPP", 14, 1, 0x7CC4FF);
      if (now - gLastInput > G_IDLE_MS) gState = G_OFF;
      break;
    }
    case G_RUN: gameStep(); gameDrawScene(false); break;
    case G_OVER: {
      if (now - gStateSince < 1200) { gameDrawScene(true); break; }
      // abwechselnd je 2 s: eigene Punkte, dann Rekord (neuer Rekord: "NEU!" in Gold)
      bool showHigh = ((now - gStateSince - 1200) / 2000) % 2;
      String s; uint32_t c;
      if (!showHigh) { s = "ENDE " + String(gScore); c = 0xF2F2F0; }
      else if (gNewHigh) { s = "NEU! " + String(gHigh); c = 0xFFE14D; }
      else { s = "TOP " + String(gHigh); c = 0xFFE14D; }
      drawStr(s, (W - strWidth(s)) / 2, 1, c);
      if (now - gStateSince > G_IDLE_MS) gState = G_OFF;
      break;
    }
    default: break;
  }
}

// Ein Tipp am Handy: starten, springen oder nach "Ende" neu starten
void gameTap() {
  gLastInput = millis();
  switch (gState) {
    case G_OFF: gameReset(); gState = G_READY; break;
    case G_READY: gameReset(); gState = G_RUN; gV = G_JUMP; gY = 0.01f; break;
    case G_RUN: if (gY == 0) { gV = G_JUMP; gY = 0.01f; } break;
    case G_OVER: if (millis() - gStateSince > 800) { gameReset(); gState = G_RUN; } break;
  }
}

void setupGameRoutes() {
  server.on("/api/game", HTTP_POST, [] {
    String a = server.arg("a");
    if (a == "stop") gState = G_OFF;
    else if (a == "st") { }   // nur Stand abfragen (Bestenliste auf der Seite)
    else if (a == "open") { if (gState == G_OFF) { gameReset(); gState = G_READY; gLastInput = millis(); } }
    else { pongStopFromRunner(); gameTap(); }
    server.send(200, "application/json",
                "{\"s\":" + String((int)gState) + ",\"p\":" + gScore + ",\"h\":" + gHigh + "}");
  });
}
