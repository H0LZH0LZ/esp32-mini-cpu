# esp32c6-mini-cpu

Eine animierte Mini-CPU auf einem 1,47"-Display: Man sieht live, wie ein
SAP-1-artiger Prozessor ein kleines Programm abarbeitet – Takt, Programmzähler,
RAM, Register, ALU und Ausgabe, Schritt für Schritt (TICK → PC → FETCH → DECODE → EXECUTE → PC + 1).

> Nachbau dieses [Instagram-Reels von robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/),
> angepasst an ein 1,47"-Display im Querformat.

![Mini-CPU im EXECUTE-Schritt (Screenshot vom Board, 2× vergrößert)](docs/screenshot_execute.png)

<!-- TODO: Foto vom echten Board einfügen, sobald das Ersatz-Display da ist -->
*Foto vom Board folgt.*

## Hardware
Eines dieser Boards – keine Verkabelung nötig. Die Firmware erkennt beim Kompilieren
am Zielchip, welches Board es ist, und wählt die Pins selbst (`board.h`).

| Board | Chip | Anschluss |
|---|---|---|
| [Waveshare ESP32-S3-LCD-1.47](https://www.waveshare.com/wiki/ESP32-S3-LCD-1.47) | ESP32-S3R8, 16 MB Flash, 8 MB PSRAM | USB-A-Stick |
| [Waveshare ESP32-C6-LCD-1.47](https://www.waveshare.com/wiki/ESP32-C6-LCD-1.47) | ESP32-C6, 4 MB Flash | USB-C |

Beide: ST7789-Display 172×320, RGB-LED, microSD, BOOT-Taste.

## Software
- Arduino IDE oder arduino-cli
- Board-Paket „esp32 by Espressif Systems“ ≥ 3.0 (getestet mit 3.3.1)
- Bibliothek [LovyanGFX](https://github.com/lovyan03/LovyanGFX) ≥ 1.3 (ältere Versionen
  kompilieren für den ESP32-S3 nicht mit Core 3.3)

## Inhalt
| Ordner | Zweck |
|---|---|
| `display_test/` | Hardware-Check: Farben, Ausrichtung, Rand-Offset, LED |
| `mini_cpu/` | Die CPU-Animation |
| `tools/flash.ps1` | Kompilieren + Flashen, erkennt Port und Chip automatisch |
| `tools/screenshot.ps1` | Holt das aktuelle Bild per USB vom Board als PNG |
| `tools/compare.ps1` | Legt einen Frame aus dem Original-Reel neben einen Screenshot |

## Schnellstart
**Mit PowerShell (empfohlen):** Board einstecken, dann im Repo-Ordner
```
.\tools\flash.ps1
```
Das Skript findet den Port, erkennt per esptool ESP32-S3 oder ESP32-C6 und baut mit
den passenden Einstellungen.

**Mit der Arduino IDE:**
| Einstellung | ESP32-S3-LCD-1.47 | ESP32-C6-LCD-1.47 |
|---|---|---|
| Board | ESP32S3 Dev Module | ESP32C6 Dev Module |
| USB CDC On Boot | Enabled | Enabled |
| Flash Size | 16MB | (Standard) |
| PSRAM | OPI PSRAM | – |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) | (Standard) |

Dann `mini_cpu/mini_cpu.ino` öffnen und hochladen. Lässt sich der S3 nicht flashen:
BOOT gedrückt halten, Stick einstecken, BOOT loslassen.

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
