# CLAUDE.md – esp32c6-mini-cpu

## Projektziel
Animierte Mini-CPU-Visualisierung (SAP-1-artig) auf dem
**Waveshare ESP32-C6-LCD-1.47** (ST7789, 172×320, Board per USB-C am Rechner).

Vorbild: [Instagram-Reel von robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/) – ein rundes 240×240-Display (GC9A01)
zeigt eine CPU bei der Arbeit: CLOCK-Signal oben, RAM (Programm), PC, Register A/B,
IR, ALU, CONTROL UNIT, OUT. Aktive Bauteile/Leitungen werden farbig hervorgehoben,
unten steht die Phase (FETCH / EXECUTE / JUMP) plus kurze Erklärung.

## Aktueller Stand (2026-11-29)
- `mini_cpu/` ist vollständig angelegt: CPU-Logik, Layout, Hervorhebungen,
  Animation (Datenpakete, Taktwelle, Aufblitzen, OUT-Puls), Startbildschirm,
  LED-Herzschlag in der Phasenfarbe, BOOT-Taste, Serial-Befehle. Läuft mit ~38 fps.
- Optik und Ablauf an das Original-Reel angeglichen (Referenz: `docs/reference/`,
  Vergleichsbilder: `docs/compare/`): feste Bauteilfarben, 6 Phasen, Glitch beim
  Phasenwechsel, TICK-Puls, abgerundete Kästen, eigene 7-Segment-Ziffern.
- **Das Display des aktuellen Boards ist beim Versand gebrochen** (Glasrisse,
  kein Bildinhalt erkennbar). Ersatz ist angefragt. Bis dahin wird das Layout
  über **Screenshots per USB** geprüft (`tools/screenshot.ps1`), die zeigen exakt
  den Sprite-Inhalt, den das Board rendert.
- Der ESP32-C6 selbst, Flashen, Serial und die RGB-LED funktionieren
  (LED-Farbreihenfolge Rot/Grün/Blau bestätigt).
- BOOT-Taste am Gerät bestätigt (kurz = Pause/Weiter, lang = Einzelschritt).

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
| `config.h` | Befehlsdauer `INSTRUCTION_MS` → `STEP_MS`, LED-Herzschlag, Taste, Pins, Overflow-Verhalten |
| `program.h` | Programm als Array (max. 16 Befehle) |
| `cpu.h/.cpp` | Zustandsautomat, liefert `CpuState` (Phase, vorherige Phase, Text, CU-Operation, aktive Bauteile als Bitmaske, Transfer/Leitung, Wert, Register vorher/nachher) – **keine Grafik** |
| `layout.h` | Alle Koordinaten (namespace `L`) und Neonfarben (namespace `C`) |
| `render.h/.cpp` | Zeichnet nur den `CpuState` in einen 320×172-Sprite (16 bit) |
| `led.h/.cpp` | Doppelschlag ("lub-dub") in der Phasenfarbe bei jeder Taktflanke, sonst Glimmen |
| `seg7.h/.cpp` | Eigene 7-Segment-Ziffern aus Sechseck-Segmenten (statt skaliertem `Font7`) |
| `button.h/.cpp` | BOOT-Taste entprellt, kurz/lang |
| `lgfx_config.h` | Kopie aus `display_test/` |

Wichtige Konventionen:
- Animation ist zeitbasiert über `simNow` (steht bei Pause still), nicht framebasiert.
- Register werden bis zur Ankunft des Datenpakets mit dem alten Wert (`prev`)
  gezeichnet, danach mit dem neuen (`regs`) und kurzem Aufblitzen.
- Farben als RGB888-`uint32_t` – LovyanGFX wandelt selbst nach RGB565.
- Schriften: `Font8x8C64` (Pixel-Retro), `Font0` (klein); Zahlen in PC/A/B/OUT über `seg7Draw`.
- Alle Kästen mit runden Ecken (`BOX_RADIUS`).
- `PIN_RGB_LED` ist im ESP32-Core ein Makro → eigene Konstanten heißen `CFG_*`.

## Hardware (laut Waveshare-Wiki ESP32-C6-LCD-1.47)
| Funktion | GPIO |
|---|---|
| LCD MOSI | 6 |
| LCD SCLK | 7 |
| LCD CS | 14 |
| LCD DC | 15 |
| LCD RST | 21 |
| LCD Backlight | 22 |
| RGB-LED (WS2812) | 8 |
| BOOT-Taste | 9 |
| SD CS / MISO | 4 / 5 (MOSI/SCLK mit LCD geteilt) |

Display: ST7789, Controller-RAM 240×320, sichtbar 172×320.
**Noch NICHT am Gerät bestätigt** (Display defekt): Spalten-Offset 34, `invert = true`,
`rgb_order = false`, Rotation 1. Sobald das Ersatz-Display da ist: `display_test`
flashen, prüfen, Werte hier als bestätigt eintragen und in `mini_cpu/lgfx_config.h` übernehmen.

## Bauen & Flashen (arduino-cli)
arduino-cli ist nicht im PATH, aber in der Arduino IDE enthalten:
`$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe`
Git liegt unter `C:\Program Files\Git\cmd\git.exe`.

Installiert: Core `esp32:esp32` 3.3.1, LovyanGFX 1.2.7. Board-Port: **COM10**.
```
arduino-cli compile --fqbn esp32:esp32:esp32c6:CDCOnBoot=cdc --build-path $env:TEMP\build_mini_cpu mini_cpu
arduino-cli upload  --fqbn esp32:esp32:esp32c6:CDCOnBoot=cdc -p COM10 --input-dir $env:TEMP\build_mini_cpu mini_cpu
```
Der erste Build dauert >10 min (Core + LovyanGFX), danach geht es schnell, solange
derselbe `--build-path` verwendet wird.

Serial lesen: Port mit DTR an / RTS aus öffnen, dann wird das Board nicht zurückgesetzt.

## Screenshots ohne Display
```
.\tools\compare.ps1 -Reference docs\reference\original_frames_1.jpg -Cell 6 -Shot shot.png -Out cmp.png
.\tools\screenshot.ps1 -Port COM10 -Out shot.png
.\tools\screenshot.ps1 -Port COM10 -Count 6 -IntervalMs 300 -Out shots\frame.png
.\tools\screenshot.ps1 -Port COM10 -Before "TN"     # Einzelschritt an, einen Schritt weiter
```
Protokoll: Board erhält `S`, sendet `#SCREENSHOT w h RGB565BE\n` + w·h·2 Bytes + `\n#END\n`.

## Arbeitsweise
- Kleine Schritte, nach jedem lauffähigen Stand committen und pushen (Commit-Messages auf Deutsch).
- Der Nutzer sieht das Display, Claude nicht: nach sichtbaren Änderungen konkret nachfragen
  (bzw. vorerst Screenshots schicken).
