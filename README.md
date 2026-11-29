# esp32c6-mini-cpu

Eine animierte Mini-CPU auf einem 1,47"-Display: Man sieht live, wie ein
SAP-1-artiger Prozessor ein kleines Programm abarbeitet – Takt, Programmzähler,
RAM, Register, ALU und Ausgabe, Schritt für Schritt (FETCH → EXECUTE → JUMP).

> Nachbau dieses [Instagram-Reels von robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/),
> angepasst an ein 1,47"-Display im Querformat.

![Mini-CPU im EXECUTE-Schritt (Screenshot vom Board, 2× vergrößert)](docs/screenshot_execute.png)

<!-- TODO: Foto vom echten Board einfügen, sobald das Ersatz-Display da ist -->
*Foto vom Board folgt.*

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
| `mini_cpu/` | Die CPU-Animation |
| `tools/screenshot.ps1` | Holt das aktuelle Bild per USB vom Board als PNG |

## Schnellstart
1. Board per USB-C anschließen
2. In der Arduino IDE Board **ESP32C6 Dev Module** wählen, „USB CDC On Boot“ aktivieren
3. `mini_cpu/mini_cpu.ino` öffnen und hochladen

## Bedienung
| Aktion | BOOT-Taste | Serial (115200 Baud) |
|---|---|---|
| Pause / Weiter | kurz drücken | `P` |
| Einzelschritt-Modus an/aus | lang drücken (0,7 s) | `T` |
| Nächster Schritt (im Einzelschritt-Modus) | kurz drücken | `N` |
| CPU neu starten | – | `R` |
| Screenshot | – | `S` (siehe `tools/screenshot.ps1`) |

Jeder Befehl läuft in sechs Phasen ab: TICK → PC → FETCH → DECODE → EXECUTE → PC + 1
(bzw. JUMP). Die RGB-LED schlägt bei jedem Takt wie ein Herz („lub-dub“), in der Farbe
der Phase. Auf der seriellen Konsole erscheint jede Phase, z. B.
`[PC      ] PC sends addr 03     | PC=03 A=35 B=3 OUT=32 IR=30`.

## Anpassen
- **Programm:** `mini_cpu/program.h` – Befehle `LDA n`, `LDB n`, `ADD`, `OUT`, `JMP n`, `NOP`
- **Tempo:** `INSTRUCTION_MS` in `mini_cpu/config.h` (Standard 3 s pro Befehl = 0,5 s pro Phase)
- **Überlauf:** `RESTART_ON_OVERFLOW` in `mini_cpu/config.h`

## Programm der Mini-CPU
```
0  LDA 5
1  LDB 3
2  ADD
3  OUT
4  JMP 2
```
Die Ausgabe zählt in 3er-Schritten hoch: 8, 11, 14, …

## Hintergrund
Die Mini-CPU basiert auf dem **SAP-1** („Simple-As-Possible“) aus Malvino & Browns
Lehrbuch *Digital Computer Electronics*, bekannt durch Ben Eaters 8-Bit-Steckbrett-Rechner.
Aufbau, Befehlszyklus, Unterschiede zum Original und Quellen: [docs/SAP-1.md](docs/SAP-1.md).

Inspiriert von [diesem Instagram-Reel](https://www.instagram.com/reel/DfaD4hCOQoc/) von [robochacha.pk](https://www.instagram.com/robochacha.pk/).
