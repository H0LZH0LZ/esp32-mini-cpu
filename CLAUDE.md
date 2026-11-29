# CLAUDE.md – esp32c6-mini-cpu

## Projektziel
Animierte Mini-CPU-Visualisierung (SAP-1-artig) auf den Waveshare-1,47"-Boards
(ST7789, 172×320). Unterstützt werden **zwei Boards**, die Firmware wählt die Pins
beim Kompilieren selbst anhand des Zielchips (`board.h`):
- **Waveshare ESP32-S3-LCD-1.47** (USB-A-Stick) – das neue Hauptboard, noch im Versand
- **Waveshare ESP32-C6-LCD-1.47** (USB-C) – Display dieses Exemplars defekt

Vorbild: [Instagram-Reel von robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/) – ein rundes 240×240-Display (GC9A01)
zeigt eine CPU bei der Arbeit: CLOCK-Signal oben, RAM (Programm), PC, Register A/B,
IR, ALU, CONTROL UNIT, OUT. Aktive Bauteile/Leitungen werden farbig hervorgehoben,
unten steht die Phase (TICK / PC / FETCH / DECODE / EXECUTE / PC + 1 / JUMP) plus kurze Erklärung.

## Aktueller Stand (2026-11-29)
- `mini_cpu/` ist vollständig: CPU-Logik, Layout, Hervorhebungen, Animation
  (Datenpakete, Taktwelle, Glitch beim Phasenwechsel, TICK-Puls, OUT-Puls),
  Startbildschirm, LED-Herzschlag in der Phasenfarbe, BOOT-Taste, Serial-Befehle.
  Läuft auf dem C6 mit ~38 fps.
- Optik und Ablauf an das Original-Reel angeglichen (Referenz: `docs/reference/`,
  Vergleichsbilder: `docs/compare/`).
- **ESP32-C6:** Display beim Versand gebrochen. Chip, Flashen, Serial, RGB-LED
  (Farbreihenfolge R/G/B) und BOOT-Taste am Gerät bestätigt. Layout wird über
  **Screenshots per USB** geprüft (`tools/screenshot.ps1`).
- **ESP32-S3:** Port vorbereitet, beide Sketche kompilieren für den S3. Board ist
  noch im Versand → **nichts davon am Gerät getestet** (Pins, LED-Typ, BOOT-GPIO,
  PSRAM-Option, Display-Werte).

### Nächster Schritt, sobald der S3 da ist
1. `.\tools\flash.ps1 -Sketch display_test -Monitor 5` (erkennt Port und Chip selbst)
2. Mit dem Nutzer prüfen: Rahmen an allen 4 Kanten, Farbbalken R G B Y C M, Text
   richtig herum (wo ist der USB-Stecker?), LED rot → grün → blau.
   Ggf. `offset_x`, `invert`, `rgb_order`, Rotation (in `lgfx_config.h` bzw.
   `LCD_ROTATION` in `config.h`) anpassen – **erstes funktionierendes Display im Projekt**.
3. Bestätigte Werte hier eintragen, `lgfx_config.h` in beide Ordner kopieren.
4. `.\tools\flash.ps1` (mini_cpu), Screenshots, BOOT-Taste (GPIO 0?) prüfen.

## Programm im RAM (`mini_cpu/program.h`)
```
0  LDA 5      ; A = 5
1  LDB 3      ; B = 3
2  ADD        ; A = A + B (über die ALU)
3  OUT        ; OUT = A
4  JMP 2      ; PC = 2
```
→ OUT zählt 8, 11, 14 … (8 Bit; bei Überlauf "OVERFLOW" und Neustart,
abschaltbar über `RESTART_ON_OVERFLOW` in `config.h`).
Opcodes (obere 4 Bit): NOP=0000, LDA=0001, LDB=0010, ADD=0011, OUT=0100, JMP=0101.

## Phasen (ein Befehl = 6 Phasen, `INSTRUCTION_MS` = 3000 → 500 ms pro Phase)
| Phase | Farbe | Aktion | Text |
|---|---|---|---|
| TICK | gelb | Taktflanke, CLOCK-Kasten und Chip-Gehäuse leuchten | `clock edge rises` |
| PC | cyan | PC → RAM-Adresse (ADDR-Bus) | `PC sends addr 03` |
| FETCH | grün | RAM → IR (DATA-Bus) | `RAM -> IR: ADD` |
| DECODE | orange | CU liest Opcode, zeigt Operation in der CU | `CU reads opcode` |
| EXECUTE | magenta | LDA/LDB: IR → A/B, ADD: ALU → A, OUT: A → OUT (Paket gelb), JMP: nur CU | `A = A + B`, `OUT = A`, `PC = 2` |
| PC + 1 | cyan | PC zählt hoch (wie im Reel erst am Befehlsende) | `next instruction` |
| JUMP | cyan | statt PC + 1 bei JMP: IR → PC | `next addr 02` |

Farben: Jedes Bauteil hat eine feste Identitätsfarbe (PC cyan, A/B violett, CU orange,
ALU grün, IR blau, RAM/OUT gelb, Chip hellgrau, ruhende Leitungen dunkles Ocker),
inaktiv auf 45 % gedimmt. Die Phasenfarbe gilt nur für Phasenwort, aktive Leitung,
Datenpaket und die LED.

Hintergrund zum SAP-1, T-Zuständen und Abweichungen vom Original: `docs/SAP-1.md`
(bei Änderungen an Befehlssatz oder Phasen mitpflegen).

## Architektur (`mini_cpu/`)
| Datei | Inhalt |
|---|---|
| `board.h` | Pins je Board, automatisch per `CONFIG_IDF_TARGET_ESP32S3/C6` gewählt (identisch in `display_test/`) |
| `config.h` | Befehlsdauer `INSTRUCTION_MS` → `STEP_MS`, LED-Herzschlag, Taste, Overflow-Verhalten |
| `program.h` | Programm als Array (max. 16 Befehle) |
| `cpu.h/.cpp` | Zustandsautomat, liefert `CpuState` (Phase, vorherige Phase, Text, CU-Operation, aktive Bauteile als Bitmaske, Transfer/Leitung, Wert, Register vorher/nachher) – **keine Grafik** |
| `layout.h` | Alle Koordinaten (namespace `L`) und Neonfarben (namespace `C`) |
| `render.h/.cpp` | Zeichnet nur den `CpuState` in einen 320×172-Sprite (16 bit) |
| `led.h/.cpp` | Doppelschlag ("lub-dub") in der Phasenfarbe bei jeder Taktflanke, sonst Glimmen |
| `seg7.h/.cpp` | Eigene 7-Segment-Ziffern aus Sechseck-Segmenten (statt skaliertem `Font7`) |
| `button.h/.cpp` | BOOT-Taste entprellt, kurz/lang |
| `lgfx_config.h` | LovyanGFX-Setup, Pins aus `board.h` (identisch in `display_test/`) |

Wichtige Konventionen:
- `board.h` und `lgfx_config.h` existieren in beiden Sketch-Ordnern und müssen
  identisch bleiben (Arduino-Sketche können keine Dateien teilen).
- Animation ist zeitbasiert über `simNow` (steht bei Pause still), nicht framebasiert.
- Register werden bis zur Ankunft des Datenpakets mit dem alten Wert (`prev`)
  gezeichnet, danach mit dem neuen (`regs`) und kurzem Aufblitzen.
- Farben als RGB888-`uint32_t` – LovyanGFX wandelt selbst nach RGB565.
- Schriften: `Font8x8C64` (Pixel-Retro), `Font0` (klein); Zahlen in PC/A/B/OUT über `seg7Draw`.
- Alle Kästen mit runden Ecken (`BOX_RADIUS`).
- `PIN_RGB_LED` ist im ESP32-Core ein Makro → eigene Konstanten heißen `CFG_*`.

## Hardware
| Funktion | ESP32-S3-LCD-1.47 | ESP32-C6-LCD-1.47 |
|---|---|---|
| LCD MOSI | 45 | 6 |
| LCD SCLK | 40 | 7 |
| LCD CS | 42 | 14 |
| LCD DC | 41 | 15 |
| LCD RST | 39 | 21 |
| LCD Backlight | 48 | 22 |
| RGB-LED | 38 (WS2812 angenommen, Typ nicht im Wiki) | 8 (WS2812, bestätigt) |
| BOOT-Taste | 0 (S3-Standard, nicht im Wiki) | 9 (bestätigt) |
| SD-Karte | SDMMC 14/15/16/17/18/21 → `bus_shared = false` | CS 4 / MISO 5, SPI mit LCD geteilt |
| Chip / Speicher | ESP32-S3R8: 16 MB Flash, 8 MB Octal-PSRAM | ESP32-C6, 4 MB Flash |
| Quelle | waveshare.com/wiki/ESP32-S3-LCD-1.47 | waveshare.com/wiki/ESP32-C6-LCD-1.47 |

Display (beide): ST7789, Controller-RAM 240×320, sichtbar 172×320, SPI2_HOST.
**Noch auf KEINEM Gerät bestätigt:** Spalten-Offset 34, `invert = true`,
`rgb_order = false`, Rotation 1.

Download-Modus S3: BOOT gedrückt halten, Stick einstecken, BOOT loslassen
(RESET ist laut Wiki nur ein unbestückter Lötpunkt).

## Bauen & Flashen
Empfohlen – erkennt Port (USB-VID 303A) und Chip (esptool) automatisch:
```
.\tools\flash.ps1                              # mini_cpu
.\tools\flash.ps1 -Sketch display_test -Monitor 5
.\tools\flash.ps1 -Chip esp32s3 -CompileOnly   # ohne Board, nur bauen
```
Build-Ordner je Sketch und Chip: `$env:TEMP\build_<sketch>_<chip>`. Der erste Build
je Chip dauert >10 min (Core + LovyanGFX), danach geht es schnell.

FQBNs (stehen in `tools/board_common.ps1`):
- C6: `esp32:esp32:esp32c6:CDCOnBoot=cdc`
- S3: `esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB`

Installiert: Core `esp32:esp32` 3.3.1, **LovyanGFX 1.3.1** (1.2.7 kompiliert für den
S3 nicht mit Core 3.3.x: `gpio_hal_iomux_func_sel` fehlt in `Bus_RGB.cpp`).
arduino-cli ist nicht im PATH, aber in der Arduino IDE enthalten:
`$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe`
Git liegt unter `C:\Program Files\Git\cmd\git.exe`.

Serial lesen: Port mit DTR an / RTS aus öffnen, dann wird das Board nicht zurückgesetzt.

## Screenshots ohne Display
```
.\tools\screenshot.ps1 -Out shot.png                       # Port automatisch
.\tools\screenshot.ps1 -Count 6 -IntervalMs 300 -Out shots\frame.png
.\tools\screenshot.ps1 -Before "TN"                        # Einzelschritt an, einen Schritt weiter
.\tools\compare.ps1 -Reference docs\reference\original_frames_1.jpg -Cell 6 -Shot shot.png -Out cmp.png
```
Protokoll: Board erhält `S`, sendet `#SCREENSHOT w h RGB565BE\n` + w·h·2 Bytes + `\n#END\n`.

## Arbeitsweise
- Kleine Schritte, nach jedem lauffähigen Stand committen und pushen (Commit-Messages auf Deutsch).
- Der Nutzer sieht das Display, Claude nicht: nach sichtbaren Änderungen konkret nachfragen
  (bzw. vorerst Screenshots schicken).
