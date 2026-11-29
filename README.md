# esp32c6-mini-cpu

Eine animierte Mini-CPU auf einem 1,47"-Display: Man sieht live, wie ein
SAP-1-artiger Prozessor ein kleines Programm abarbeitet – Takt, Programmzähler,
RAM, Register, ALU und Ausgabe, Schritt für Schritt (FETCH → EXECUTE → JUMP).

## Hardware
- [Waveshare ESP32-C6-LCD-1.47](https://www.waveshare.com/wiki/ESP32-C6-LCD-1.47)
  (ESP32-C6, ST7789 172×320, RGB-LED, microSD) – keine Verkabelung nötig

## Software
- Arduino IDE oder arduino-cli
- Board-Paket „esp32 by Espressif Systems“ ≥ 3.0
- Bibliothek [LovyanGFX](https://github.com/lovyan03/LovyanGFX)

## Inhalt
| Ordner | Zweck |
|---|---|
| `display_test/` | Hardware-Check: Farben, Ausrichtung, Rand-Offset, LED |
| `mini_cpu/` | Die CPU-Animation (in Arbeit) |

## Schnellstart
1. Board per USB-C anschließen
2. In der Arduino IDE Board **ESP32C6 Dev Module** wählen, „USB CDC On Boot“ aktivieren
3. `display_test/display_test.ino` öffnen und hochladen

## Programm der Mini-CPU
```
0  LDA 5
1  LDB 3
2  ADD
3  OUT
4  JMP 2
```
Die Ausgabe zählt in 3er-Schritten hoch.

Inspiriert von einem Reel von robochacha.pk.
