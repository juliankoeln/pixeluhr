# Pixel-Uhr

Eigene, bewusst einfache Firmware für die selbstgebaute Pixel-Uhr (ESP32 + WS2812B-Matrix 8x32).

## Was sie kann
- Einrichtung über eigenes WLAN „Pixel-Uhr-xxxx“ (Passwort `pixel-xxxx`, gleiche 4 Zeichen), danach erreichbar unter http://pixeluhr.local
- Uhrzeit aus dem Internet (NTP, deutsche Zeitzone) mit Wochentagsleiste, Farbe wählbar
- Eigener Text mit Farbe: einmal zeigen oder immer wieder im Wechsel mit der Uhr (bleibt nach Neustart)
- Helligkeit, Live-Vorschau der Matrix auf der Webseite
- Updates: Datei auf der Webseite einspielen, oder automatisch nachts um 3 Uhr vom neuesten GitHub-Release (abschaltbar). Startet eine neue Version dreimal nicht sauber, springt die Uhr zur vorherigen zurück.
- BOOT-Taste 5 s halten = WLAN-Daten löschen

## Firmware bekommen
GitHub baut bei jedem Push automatisch (Reiter **Actions** → letzter Lauf → unten **Artifacts** → `pixeluhr-firmware`).
- `pixeluhr-factory.bin`: erstes Flashen per https://web.esphome.io (ab Adresse 0)
- `pixeluhr-update.bin`: nur das Programm, für spätere Updates

Selbst bauen: VS Code + PlatformIO, dann `pio run`.

## Neue Version an alle Uhren verteilen
1. Änderung hochladen und erst auf der eigenen Uhr testen (Artifact `pixeluhr-firmware-0.0.0-dev`, Datei über die Webseite einspielen).
2. Auf GitHub: **Releases → Draft a new release**, Tag z. B. `v0.3.0` (immer höher als die letzte), Titel und kurze Beschreibung, **Publish release**.
3. GitHub baut die Version und hängt `pixeluhr-update.bin` und `version.json` an das Release. Alle Uhren holen es sich in der nächsten Nacht.

Ein Release als „Pre-release“ markiert wird von den Uhren nicht automatisch geholt.

## Verkabelung
Datenleitung GPIO 32 (über 330 Ω), Matrix spaltenweise im Zickzack. Falls das Bild gespiegelt ist: `FLIP_X` / `FLIP_Y` in `src/main.cpp`.

## Demo
`demo/index.html` ist die echte Webseite mit simulierter Matrix, zum Ausprobieren im Browser. Neu erzeugen nach Änderungen an `src/web.h` oder `src/font.h`: `python3 demo/build.py`.

## Fremder Code
- `src/qr.h`: [qrcode-generator](https://github.com/kazuhikoarase/qrcode-generator) 1.4.4, Copyright (c) 2009 Kazuhiko Arase, MIT-Lizenz.
- `src/certs.h`: öffentliche Stammzertifikate aus der Mozilla-Liste.
