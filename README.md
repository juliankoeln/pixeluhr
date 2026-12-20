# Pixel-Uhr

Eigene, bewusst einfache Firmware für die selbstgebaute Pixel-Uhr (ESP32 + WS2812B-Matrix 8x32).

## Was sie kann (Version 0.2.0)
- Einrichtung über eigenes WLAN „Pixel-Uhr-XXXX“ (Passwort `pixel-xxxx`), danach erreichbar unter http://pixeluhr.local
- Uhrzeit aus dem Internet (NTP, deutsche Zeitzone) mit Wochentagsleiste, Farbe wählbar
- Eigener Text mit Farbe: einmal zeigen oder immer wieder im Wechsel mit der Uhr (bleibt nach Neustart)
- Helligkeit, Live-Vorschau der Matrix auf der Webseite
- BOOT-Taste 5 s halten = WLAN-Daten löschen

## Firmware bekommen
GitHub baut bei jedem Push automatisch (Reiter **Actions** → letzter Lauf → unten **Artifacts** → `pixeluhr-firmware`).
- `pixeluhr-factory.bin`: erstes Flashen per https://web.esphome.io (ab Adresse 0)
- `pixeluhr-update.bin`: nur das Programm, für spätere Updates

Selbst bauen: VS Code + PlatformIO, dann `pio run`.

## Verkabelung
Datenleitung GPIO 32 (über 330 Ω), Matrix spaltenweise im Zickzack. Falls das Bild gespiegelt ist: `FLIP_X` / `FLIP_Y` in `src/main.cpp`.

## Demo
`demo/index.html` ist die echte Webseite mit simulierter Matrix, zum Ausprobieren im Browser. Neu erzeugen nach Änderungen an `src/web.h` oder `src/font.h`: `python3 demo/build.py`.
