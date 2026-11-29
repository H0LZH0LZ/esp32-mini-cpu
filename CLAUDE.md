# CLAUDE.md – esp32c6-mini-cpu

## Projektziel
Animierte Mini-CPU-Visualisierung (SAP-1-artig) auf dem
**Waveshare ESP32-C6-LCD-1.47** (ST7789, 172×320, Board per USB-C am Rechner).

Vorbild: Instagram-Reel von robochacha.pk – ein rundes 240×240-Display (GC9A01)
zeigt eine CPU bei der Arbeit: CLOCK-Signal oben, RAM (Programm), PC, Register A/B,
IR, ALU, CONTROL UNIT, OUT. Aktive Bauteile/Leitungen werden farbig hervorgehoben,
unten steht die Phase (FETCH / EXECUTE / JUMP) plus kurze Erklärung
(z. B. „PC sends addr 03“, „RAM -> IR“, „PC = 2“).

## Programm im RAM
```
0  LDA 5
1  LDB 3
2  ADD        ; A = A + B
3  OUT        ; OUT = A
4  JMP 2
```
→ OUT zählt in 3er-Schritten hoch (… 32, 35, 38, 41 …).

## Anforderungen
- Querformat 320×172, Datenfluss links → rechts (RAM → Bus → Register/ALU → OUT)
- Flüssig ohne Flackern: komplettes Frame in einen Sprite (LGFX_Sprite, 16 bit ≈ 110 KB), dann pushen
- **LovyanGFX** (TFT_eSPI macht mit ESP32-C6 / Core 3.x Probleme)
- Onboard-RGB-LED (GPIO 8) blinkt im CPU-Takt
- Retro-Look: dunkler Hintergrund, Neonfarben, kleine Pixel-Schrift
- Kompatibel mit Arduino IDE / arduino-cli, Core „esp32 by Espressif“ ≥ 3.0
- Taktgeschwindigkeit leicht änderbar (Konstante), später evtl. per BOOT-Taste Schrittbetrieb

## Hardware (laut Waveshare-Wiki ESP32-C6-LCD-1.47)
| Funktion | GPIO |
|---|---|
| LCD MOSI | 6 |
| LCD SCLK | 7 |
| LCD CS | 14 |
| LCD DC | 15 |
| LCD RST | 21 |
| LCD Backlight | 22 |
| RGB-LED | 8 |
| SD CS / MISO | 4 / 5 (MOSI/SCLK mit LCD geteilt) |

Display: ST7789, Controller-RAM 240×320, sichtbar 172×320 → **Spalten-Offset 34**
(noch am Gerät bestätigen). Invertierung vermutlich an.

## Projektstruktur
- `display_test/` – Hardware-Check: Farbbalken, Rotation, Offset, Rahmen, LED
- `mini_cpu/` – das eigentliche Projekt (noch anzulegen)
- `display_test/lgfx_config.h` – Board-Konfiguration, wird später für `mini_cpu/` übernommen

## Vorgehen
1. `display_test` flashen. Prüfen: Rahmen sitzt exakt am Rand? Farben korrekt
   (Rot ist rot)? Text richtig herum? Wenn nicht: Offset / invert / rgb_order /
   Rotation in `lgfx_config.h` anpassen.
2. CPU-Logik als Zustandsautomat (Mikroschritte pro Befehl: FETCH-Adresse,
   FETCH-Befehl, DECODE, EXECUTE …), unabhängig von der Grafik, mit Serial-Ausgabe.
3. Grafik: statisches Layout, dann Hervorhebungen je Mikroschritt, dann Animation
   (Datenpakete, die über Leitungen wandern).
4. Nach jedem funktionierenden Schritt flashen und committen.

## Bauen & Flashen (arduino-cli)
```
arduino-cli core install esp32:esp32
arduino-cli lib install LovyanGFX
arduino-cli compile --fqbn esp32:esp32:esp32c6 display_test
arduino-cli upload  --fqbn esp32:esp32:esp32c6 -p <PORT> display_test
arduino-cli monitor -p <PORT> -c baudrate=115200
```
Für Serial über USB: Board-Option „USB CDC On Boot: Enabled“
(`--fqbn esp32:esp32:esp32c6:CDCOnBoot=cdc`).
