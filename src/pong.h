// Spiel "Ping Pong": Schläger links (Spieler 1) und rechts (Spieler 2 oder die Uhr), bis 5 Punkte.
// Gesteuert per Handy: Hoch/Runter gedrückt halten.
#pragma once

#define P_PAD 3               // Schlägerhöhe
#define P_WIN 5               // gespielt wird bis 5
#define P_HUMAN_MS 15000UL    // so lange nach dem letzten Tipp gilt rechts als Mensch, sonst spielt die Uhr
#define P_IDLE_MS 20000UL     // ohne Eingabe zurück zur Uhr (auch nach Spielende)

enum PState : uint8_t { P_OFF, P_SERVE, P_PLAY, P_POINT, P_OVER };
PState pState = P_OFF;
float pPad[2] = {2.5f, 2.5f};     // obere Kante der Schläger
int8_t pDir[2] = {0, 0};          // -1 hoch, 0 still, 1 runter
float pBx, pBy, pVx, pVy;
int pScore[2] = {0, 0};
int pLastWinner = 0;
uint32_t pSince = 0, pLastInput = 0, pHumanRight = 0, pJoinMsg = 0;   // pJoinMsg: bis wann "SPIELER 2!" steht

void pongStopFromRunner() { pState = P_OFF; }

void pongServe(int towards) {
  pBx = W / 2.0f - 0.5f; pBy = 1 + esp_random() % 6;
  pVx = towards ? 0.32f : -0.32f;
  pVy = ((esp_random() % 2) ? 1 : -1) * (0.12f + (esp_random() % 10) / 60.0f);
  pState = P_SERVE; pSince = millis();
}

void pongStart() {
  pScore[0] = pScore[1] = 0; pPad[0] = pPad[1] = 2.5f; pDir[0] = pDir[1] = 0;
  pongServe(esp_random() % 2);
}

bool pongRightIsHuman() { return pHumanRight && millis() - pHumanRight < P_HUMAN_MS; }

void pongMovePads() {
  for (int i = 0; i < 2; i++) {
    if (i == 1 && !pongRightIsHuman()) {
      // Die Uhr spielt: folgt dem Ball, aber nicht perfekt
      float target = pBy - 1;
      float sp = pVx > 0 ? 0.16f : 0.06f;
      if (pPad[1] < target - 0.4f) pPad[1] += sp; else if (pPad[1] > target + 0.4f) pPad[1] -= sp;
    } else pPad[i] += pDir[i] * 0.3f;
    pPad[i] = constrain(pPad[i], 0.0f, (float)(H - P_PAD));
  }
}

// Trifft der Ball den Schläger? Dann abprallen, je nach Trefferpunkt schräger
bool pongHit(int side) {
  float top = pPad[side];
  if (pBy + 0.5f < top || pBy - 0.5f > top + P_PAD) return false;
  float rel = (pBy - (top + P_PAD / 2.0f)) / (P_PAD / 2.0f);    // -1 oben ... 1 unten
  float speed = min(0.8f, fabsf(pVx) * 1.07f);
  pVx = side == 0 ? speed : -speed;
  pVy = constrain(pVy + rel * 0.18f, -0.45f, 0.45f);
  if (fabsf(pVy) < 0.05f) pVy = 0.08f;
  return true;
}

void pongStep() {
  pongMovePads();
  if (pState != P_PLAY) return;
  pBx += pVx; pBy += pVy;
  if (pBy < 0) { pBy = -pBy; pVy = -pVy; }
  if (pBy > H - 1) { pBy = 2 * (H - 1) - pBy; pVy = -pVy; }
  if (pVx < 0 && pBx <= 1) {
    if (pongHit(0)) pBx = 1;
    else if (pBx < -0.5f) { pScore[1]++; pLastWinner = 1; pState = P_POINT; pSince = millis(); }
  } else if (pVx > 0 && pBx >= W - 2) {
    if (pongHit(1)) pBx = W - 2;
    else if (pBx > W - 0.5f) { pScore[0]++; pLastWinner = 0; pState = P_POINT; pSince = millis(); }
  }
}

void pongDrawField() {
  for (int y = 0; y < H; y += 2) px(W / 2, y, 0x202020);                // Mittellinie
  for (int k = 0; k < P_PAD; k++) {
    px(0, (int)(pPad[0] + 0.5f) + k, 0x7CC4FF);
    px(W - 1, (int)(pPad[1] + 0.5f) + k, pongRightIsHuman() ? 0xFF7EB6 : 0xFFB02E);
  }
}

void pongFrame() {
  uint32_t now = millis();
  if (pDir[0] || pDir[1]) pLastInput = now;   // Knopf wird gerade gehalten
  if (now - pLastInput > P_IDLE_MS) { pState = P_OFF; return; }
  if (pJoinMsg && (int32_t)(pJoinMsg - now) > 0) {   // kurz zeigen, dass jemand dazugekommen ist
    drawStr("DUELL!", (W - strWidth("DUELL!")) / 2, 1, 0xFF7EB6);
    return;
  }
  switch (pState) {
    case P_SERVE:
      pongMovePads(); pongDrawField();
      if ((now / 200) % 2) px((int)(pBx + 0.5f), (int)(pBy + 0.5f), 0xF2F2F0);   // Ball blinkt kurz
      if (now - pSince > 1000) pState = P_PLAY;
      break;
    case P_PLAY:
      pongStep(); pongDrawField();
      px((int)(pBx + 0.5f), (int)(pBy + 0.5f), 0xF2F2F0);
      break;
    case P_POINT: {
      String s = String(pScore[0]) + ":" + String(pScore[1]);
      drawStr(s, (W - strWidth(s)) / 2, 1, pLastWinner ? 0xFF7EB6 : 0x7CC4FF);
      if (now - pSince > 1500) {
        if (pScore[0] >= P_WIN || pScore[1] >= P_WIN) { pState = P_OVER; pSince = now; }
        else pongServe(pLastWinner == 0 ? 1 : 0);
      }
      break;
    }
    case P_OVER: {
      bool leftWon = pScore[0] > pScore[1];
      // allein gegen die Uhr: GEWONNEN/VERLOREN, zu zweit: wer gewonnen hat
      String s = pongRightIsHuman() ? (leftWon ? "LINKS!" : "RECHTS!") : (leftWon ? "GEWONNEN" : "VERLOREN");
      if ((now - pSince) / 1500 % 2) s = String(pScore[0]) + ":" + String(pScore[1]);
      drawStr(s, (W - strWidth(s)) / 2, 1, leftWon ? 0x7CC4FF : 0xFF7EB6);
      if (now - pSince > 12000) pState = P_OFF;   // nach dem Ergebnis von selbst zurück zur Uhr
      break;
    }
    default: break;
  }
}

void setupPongRoutes() {
  // a=start | dir (p=1/2, d=-1/0/1) | stop
  server.on("/api/pong", HTTP_POST, [] {
    String a = server.arg("a");
    int p = server.arg("p") == "2" ? 1 : 0;
    if (a == "hb") {                      // Controller rechts ist noch offen (zählt nicht als Tipp)
      if (p == 1 && pState != P_OFF) pHumanRight = millis();
    } else if (a == "join") {             // Spieler 2 öffnet den Controller
      if (pState == P_OFF) { gState = G_OFF; pongStart(); }
      if (p == 1) { if (!pongRightIsHuman()) pJoinMsg = millis() + 1800; pHumanRight = millis(); }
      pLastInput = millis();
    } else if (a == "leave") {            // Spieler 2 hört auf: die Uhr übernimmt rechts
      if (p == 1) pHumanRight = 0;
    } else {
      pLastInput = millis();
      if (p == 1) pHumanRight = millis();
    }
    if (a == "stop") pState = P_OFF;
    else if (a == "start") { gState = G_OFF; pongStart(); }
    else if (a == "dir") {
      if (pState == P_OFF) { gState = G_OFF; pongStart(); }
      if (pState == P_OVER && server.arg("d") != "0") pongStart();
      // Jeder Befehl schiebt den Schläger sofort 1 Pixel (Halten = Handy schickt wiederholt).
      // So gibt es kein Nachrutschen, wenn das Loslassen verspätet ankommt.
      int d = constrain(server.arg("d").toInt(), -1, 1);
      pPad[p] = constrain(pPad[p] + d, 0.0f, (float)(H - P_PAD));
      pDir[p] = 0;
    }
    server.send(200, "application/json",
                "{\"s\":" + String((int)pState) + ",\"l\":" + pScore[0] + ",\"r\":" + pScore[1] + ",\"h\":" + (pongRightIsHuman() ? 1 : 0) + "}");
  });
}
