# CLAUDE.md – esp32-mini-cpu

## Projektziel
Animierte Mini-CPU-Visualisierung (SAP-1-artig) auf den Waveshare-1,47"-Boards
(172×320). Die Firmware wählt die Pins beim Kompilieren selbst anhand des Zielchips bzw.
Arduino-Boards (`board.h`); Boards mit gleichem Chip brauchen einen Schalter (`-D…`, siehe unten):
- **Waveshare ESP32-S3-LCD-1.47** (USB-A-Stick) – das Hauptboard, läuft
- **Waveshare ESP32-C6-LCD-1.47** (USB-C) – Display dieses Exemplars defekt
- **LILYGO T-Display-S3** (USB-C, 1,9" ST7789 170×320 am 8-Bit-Parallelbus, keine RGB-LED) –
  gleicher Chip wie der Waveshare-S3, darum eigenes Arduino-Board `esp32:esp32:lilygo_t_display_s3`
  (setzt `ARDUINO_LILYGO_T_DISPLAY_S3`, wird in `board.h` zuerst geprüft). **Am Gerät getestet, läuft** (vom Nutzer bestätigt am 2026-12-25).
- Seit 2026-12-29 mitgebaut, **noch nicht am Gerät getestet** (Pins aus Waveshare-Doku und -Demos):
  - **ESP32-C3-LCD-1.47** (`esp32c3`): ST7789, SCLK 7, MOSI 5, DC 8; CS, Reset und Hintergrundlicht (PWM) an einem
    I2C-Portexpander 0x24 (SDA 4, SCL 3; Reg. 0x02 Richtung, 0x03 Ausgänge IO0 = CS, IO1 = RST, IO2 = SD-CS, 0x05 PWM),
    `BOARD_LCD_EXPANDER`, `lcdPrepare()` in `lgfx_config.h`. BOOT 9, keine RGB-LED. Waveshare-Beispiele nutzen 180 px
    Breite ab Offset 30, wir 172 ab 34 (wie die anderen).
  - **ESP32-C5-LCD-1.47** (`esp32c5`): ST7789, SCLK 7, MOSI 6, CS 23, DC 24, RST 26, BL 10, LED 8, BOOT 28 (Strapping-Pin,
    nur aus dem Datenblatt). **Bootloader bei 0x2000** (Manifest!).
  - **ESP32-S3-LCD-1.47B** (`-DWAVESHARE_S3_LCD_147B`): wie S3-LCD-1.47, aber USB-C und Hintergrundlicht an GPIO 46.
  - DMA auf allen RISC-V-Chips aus (wie beim C6), beim S3-LCD-1.47B an.
  - Projektseite: eine Board-Auswahl (`select.fwboard`, Option `data-m`) setzt das Manifest des einen
    Installationsknopfs: `manifest.json` (S3/C3/C5/C6 nach Chip), `manifest-tdisplay-s3.json`, `manifest-s3-147b.json`.
    Reihenfolge (Wunsch des Nutzers): LILYGO oben, dann Waveshare nach Rechenleistung aufsteigend:
    C3, C6, C5, S3-LCD-1.47 (USB-A), S3-LCD-1.47B; Anschluss in Klammern. Gleiche Reihenfolge in den Board-Tabellen.
  - Touch-Versionen (S3-/C6-Touch-LCD-1.47, JD9853) will der Nutzer nicht unterstützt haben (2026-12-29).

Vorbild: [Instagram-Reel von robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/) – ein rundes 240×240-Display (GC9A01)
zeigt eine CPU bei der Arbeit: CLOCK-Signal oben, RAM (Programm), PC, Register A/B,
IR, ALU, CONTROL UNIT, OUT. Aktive Bauteile/Leitungen werden farbig hervorgehoben,
unten steht die Phase (TICK / PC / FETCH / DECODE / EXECUTE / PC + 1 / JUMP) plus kurze Erklärung.

## Aktueller Stand (2026-12-07)
- `mini_cpu/` ist vollständig: CPU-Logik, Layout, Hervorhebungen, Animation
  (Datenpakete, Taktwelle, Überblendung beim Phasenwechsel an fester Stelle, TICK-Puls, OUT-Puls),
  Startbildschirm (auch bei Programmwechsel), LED in der Phasenfarbe (Einzelschritt/Zeitlupe: Doppelschlag), BOOT-Taste, Serial-Befehle, MAR,
  Adressbefehle (STA, ADD addr, SUB addr), vier Programme, Reel- und SAP-1-Modus.
  Läuft auf dem C6 mit ~32 fps (ohne SPI-DMA, siehe Hardware).
- Web-Flasher auf GitHub Pages (ESP Web Tools) mit laufender Browser-Emulation der Firmware
  (`emu/`); Vorschau-GIF `docs/mini_cpu.gif` für README/Doku und als Rückfall.
- Optik und Ablauf an das Original-Reel angeglichen (Referenz: `docs/reference/`,
  Vergleichsbilder: `docs/compare/`).
- **ESP32-C6:** Display beim Versand gebrochen. Chip, Flashen, Serial, RGB-LED
  (Farbreihenfolge R/G/B) und BOOT-Taste am Gerät bestätigt. Layout wird über
  **Screenshots per USB** geprüft (`tools/screenshot.ps1`).
- **ESP32-S3:** am 2026-12-07 erstmals geflasht (war COM9), läuft mit ~38 fps inkl. SPI-DMA.
  Per Foto bestätigt: LCD-Pins, Farben (`invert`, `rgb_order`), Rotation 1 (Text richtig
  herum, USB-Stecker rechts), Bildlage. Die Display-Ecken sind abgerundet (~22 px Radius),
  deshalb halten oberste und unterste Zeile `CORNER_INSET` Abstand (`layout.h`).
  Taktzeile oben und Textzeile unten sind gleich hoch, der Mittelteil hängt an `MID_Y`.

LED (GPIO 38, WS2812) und BOOT-Taste (GPIO 0) vom Nutzer am S3 bestätigt.

### Am S3 noch offen (optional)
- Offset 34 pixelgenau: `.\tools\flash.ps1 -Sketch display_test` (weißer Rahmen an allen Kanten)

## Programme im RAM (`mini_cpu/program.h`)
Umschalten: Doppelklick BOOT oder Serial `1` – `4`. Zeitlupe: BOOT sehr lang (ab 2 s) oder Serial `Z`. Start: `DEFAULT_PROGRAM` in `config.h`, überschrieben von der Einstellung der Weboberfläche (NVS). Dreifachklick BOOT: WLAN-Infoschirm.

**1 – Zweierpotenzen (Standard)**
```
0  LDA 1      ; A = 1
1  OUT
2  STA 15     ; RAM[15] = A
3  ADD 15     ; (ADDM) B = RAM[15], A = A + B
4  JMP 1
F  0          ; Datenzelle
```
→ OUT 1, 2, 4 … 128, dann 256 → OVERFLOW (A = 0) und Neustart.

**2 – Countdown**
```
0  ADD 14  /  1  OUT  /  2  SUB 15  /  3  JMP 1  /  E  100  /  F  10
```
→ OUT 100, 90 … 10, 0, dann −10 → OVERFLOW (A = 246) und Neustart (~2 min pro Runde).

**3 – Zickzack +4/−2**
```
0  ADD 14  /  1  OUT  /  2  SUB 15  /  3  OUT  /  4  JMP 0  /  E  4  /  F  2
```
→ OUT 4, 2, 6, 4, 8, 6 …, ALU zeigt abwechselnd „+“ und „−“; Überlauf erst nach ~36 min.

**4 – Reel-Demo** (Zeile für Zeile wie im Instagram-Vorbild)
```
0  LDA 5  /  1  LDB 3  /  2  ADD  /  3  OUT  /  4  JMP 2
```
→ OUT 8, 11, 14 … 254, dann 257 → OVERFLOW und Neustart.

Opcodes (obere 4 Bit): NOP=0000, LDA n=0001, LDB n=0010, ADD=0011, OUT=0100,
JMP=0101, STA addr=0110, ADDM addr=0111 (im Display "ADD addr"), SUB addr=1000 (A − B; unter 0 ebenfalls OVERFLOW). LDA/LDB laden
Werte direkt (wie im Reel), Adressbefehle laufen über den MAR.
Programme bestehen aus `INS(addr, op, operand)` und `DAT(addr, wert)`; die
RAM-Anzeige listet nur diese belegten Zellen (max. 7 ohne Scrollen, ab 7 Zellen engere Zeilen `RAM_ROW_H_TIGHT`).

## Ablauf-Modi (Serial `M`, Standard `DEFAULT_MODE` in `config.h`)
Jede Phase dauert `PHASE_MS` = 500 ms.

**Reel-Modus (Standard)**
| Phase | Farbe | Aktion | Text |
|---|---|---|---|
| TICK | gelb | Taktflanke, CLOCK-Kasten und Chip-Gehäuse leuchten | `clock edge rises` |
| PC | cyan | PC → MAR (ADDR-Bus) | `PC sends addr 03` |
| FETCH | grün | RAM[MAR] → IR (DATA-Bus) | `RAM -> IR: ADD 15` |
| DECODE | orange | CU liest Opcode, zeigt Operation in der CU | `CU reads opcode` |
| EXECUTE | magenta | 1–3 Teilschritte: IR → A/B, ADD/SUB (A und B → ALU, „+“ bzw. „−“, Ergebnis grün → A), A → OUT (Paket gelb), IR → MAR, RAM → B, A → RAM; JMP: IR → PC (Paket cyan) | `A = A + B`, `IR -> MAR: 15`, `RAM[15] -> B`, `A -> RAM[15]` |
| PC + 1 | cyan | PC zählt hoch (wie im Reel erst am Befehlsende) | `next instruction` |
| JUMP | cyan | statt PC + 1 bei JMP: PC steht schon auf dem Ziel, Schild „JUMP“ über dem PC | `next addr 02` |

**SAP-1-Modus:** T1 PC → MAR, T2 PC + 1, T3 RAM → IR, T4–T6 Ausführung (leere T
grau als IDLE). Kein TICK/DECODE.

Bei Einzelschritt oder Pause steht rechts oben das Schild STEP / PAUSE (`MODE_BOX_*`); die Taktwelle endet dann samt
Pfeil `MODE_BOX_GAP` links davor (gleicher Zeitmaßstab), sonst verdeckt das Schild genau die aktuelle Flanke.

T-Anzeige T1…T6 in der CLOCK-Zeile in **beiden** Modi (links T1–T6, dann „CLOCK“ direkt vor der Taktwelle; die Welle rollt, „jetzt“ ist rechts, dort markiert ein kleiner weißer Pfeil die Flanke, `CLK_EDGE_ARROW_GAP`). Reel-Modus: `Cpu::reelTState()`
ordnet die Phase dem SAP-1-T-Zustand zu (PC = T1, PC + 1 = T2, FETCH = T3, Execute-
Teilschritte = T4–T6 (JMP: EXECUTE = T4); TICK/DECODE/JUMP/CU-only = 0 → kein Kästchen).

Farben: Jedes Bauteil hat eine feste Identitätsfarbe (PC cyan, A/B violett, CU orange,
ALU grün, IR blau, RAM/MAR/OUT gelb, Datenzellen hellblau, Chip hellgrau, ruhende
Leitungen dunkles Ocker), inaktiv auf 45 % gedimmt. Die Phasenfarbe gilt nur für
Phasenwort, aktive Leitung, Datenpaket und die LED.

Datenwege RAM ↔ A/B laufen über die DATA-Leitung durch das IR auf den internen Bus
(im festen Layout gibt es keinen eigenen Weg); inaktive Kästen sind schwarz gefüllt,
damit die Leitungen darunter verschwinden. IR → MAR läuft links aus dem IR an der
inneren Chipkante hoch.

Hintergrund zum SAP-1, T-Zuständen und Abweichungen vom Original: `docs/SAP-1.md`
bzw. `docs/SAP-1.en.md` (bei Änderungen an Befehlssatz oder Phasen mitpflegen).

## Architektur (`mini_cpu/`)
| Datei | Inhalt |
|---|---|
| `board.h` | Pins je Board, automatisch per `CONFIG_IDF_TARGET_ESP32S3/C6` gewählt (identisch in `display_test/`) |
| `config.h` | `PHASE_MS`, Startprogramm/-modus, LED, Taste (inkl. Doppelklick), Overflow-Verhalten |
| `program.h` | Programme als RAM-Abbild (`INS`/`DAT`), Liste `PROGRAMS` |
| `app.h/.cpp` | Ablaufsteuerung (Klasse `App`): Startbildschirm ohne Warteschleife (auch bei jedem Programmwechsel, Begrüßung auf Serial nur einmal), Takt/`simNow`, Pause, Einzelschritt, Programm/Modus, Zeitlupe, LED-Farben, Serial-Protokoll; Eingaben über `onButton`/`onChar` (während des Startbildschirms ignoriert). Wird auch von der Browser-Emulation benutzt |
| `mini_cpu.ino` | Nur Hardware: Display, Sprite, BOOT-Taste, Serial-Eingabe, Screenshot (`S`), FPS |
| `cpu.h/.cpp` | Zustandsautomat mit Schritt-Warteschlange (Fetch fest, Execute nach dem Fetch geplant), liefert `CpuState` (Modus, Phase, T-Zustand, Text, CU-Operation, aktive Bauteile, Transfer, Wert, Register + RAM vorher/nachher) – **keine Grafik** |
| `layout.h` | Alle Koordinaten (namespace `L`) und Neonfarben (namespace `C`) |
| `render.h/.cpp` | Zeichnet nur den `CpuState` in einen 320×172-Sprite (16 bit) |
| `led.h/.cpp` | Blitz in der Phasenfarbe: Automatik ein gedimmter Schlag, Einzelschritt und Zeitlupe Doppelschlag |
| `seg7.h/.cpp` | Eigene 7-Segment-Ziffern; unbeleuchtete Segmente werden in die echte Hintergrundfarbe gemischt |
| `button.h/.cpp` | BOOT-Taste entprellt: kurz, doppelt, dreifach (→ WLAN-Infoschirm), lang (0,7–2 s, beim Loslassen → Einzelschritt), sehr lang (ab 2 s, beim Halten → Zeitlupe); auch in der Emulation (Demo-Tasten) |
| `lgfx_config.h` | LovyanGFX-Setup, Pins aus `board.h` (identisch in `display_test/`) |
| `net.h/.cpp` | WLAN: Hotspot immer an wie beim Textdisplay, dazu bis zu 8 Heimnetze, mDNS, Einstellungen (NVS), Protokoll und Webserver in eigenem Task; spricht mit `App` nur über Tasten-Warteschlange, JSON-Kopie und `Settings` (`net::poll` in `loop()`). Nicht in der Emulation, Einzelheiten unten |
| `web_page.h` | **Erzeugt** von `tools/make_esp_page.py` (Seite gzip + Raleway), nie von Hand ändern |

Wichtige Konventionen:
- `board.h` und `lgfx_config.h` existieren in beiden Sketch-Ordnern und müssen
  identisch bleiben (Arduino-Sketche können keine Dateien teilen).
- Animation ist zeitbasiert über `simNow` (steht bei Pause still), nicht framebasiert.
- Register werden bis zur Ankunft des Datenpakets mit dem alten Wert (`prev`)
  gezeichnet, danach mit dem neuen (`regs`) und kurzem Aufblitzen.
- Farben als RGB888-`uint32_t` – LovyanGFX wandelt selbst nach RGB565.
- WLAN-Infoschirm (`drawInfo`) in **Raleway** 15 px, Stärke 600 (Wunsch des Nutzers vom 2026-12-30: Raleway; geglättet ist meine Wahl
  nach „Schriften mit geglätteten Kanten“ im gemeinsamen Standard): eigenes 4-Bit-Format
  `mini_cpu/raleway_font.h` (erzeugt von `tools/make_raleway_font.py` aus `web/font.woff2`, gleich hohe Ziffern, ~5 KB, Lizenz
  `mini_cpu/LICENSE.Raleway`), gezeichnet mit `drawSmooth` durch Mischen mit `C::BG` – nur auf einfarbigem Hintergrund benutzen.
  Die Emulation braucht dafür nur `drawPixel`. Im CPU-Bild bleibt Spleen (Raleway ist unter ~12 px nicht lesbar).
- Schriften: **Spleen** (BSD-2, `mini_cpu/spleen_fonts.h`, erzeugt von `tools/make_spleen_font.py`,
  Lizenz `mini_cpu/LICENSE.Spleen`): `FONT_S` = 5×8 für fast alles, `FONT_L` = 8×16 für Phasenwort, Erklärzeile
  und Startbildschirm-Titel (dort doppelt). Format LovyanGFX/Adafruit `GFXfont` (Vorschub je
  Zeichen), die Emulation liest dasselbe. „M“ und „W“ in 5×8 sind angepasst (5 px breit,
  `OVERRIDES_5X8` im Skript, Vorschub 6 → 1 px Abstand zum nächsten Zeichen), im Original fehlte
  ihnen die Mittelspitze. Textbreiten deshalb immer mit `textWidth()`, nie Zeichenzahl × 5. Zahlen in PC/A/B/OUT über `seg7Draw`. (Vorher C64 8×8 + Font0, am 2026-11-29 ersetzt.)
- Alle Kästen mit runden Ecken (`BOX_RADIUS`).
- Startbildschirm (`drawSplash`): „ESP32 MINI CPU“ in einer Zeile (Spleen 8×16, doppelt) und
  Untertitel im Grün des Ladebalkens, darunter in gleicher Schrift, Farbe und Schreibweise das Programm, z. B.
  „PROGRAM 3  //  ZIGZAG +4/-2“ (`Program::name`, in Großbuchstaben), kein Schatten/Neon. Alle Zeilen Spleen 8×16.
  Im Betrieb steht „P3“ unten rechts (`PROG_NO_X`) und wechselt synchron zum Phasenwort die Farbe (`PHASE_FADE_MS`).
  Erklärzeile linksbündig mit dem Chip (`INFO_X = CHIP_X`), nicht zentriert: sonst springt der Textanfang bei jeder Phase. Phasenwort: Überblendung an fester
  Stelle (`PHASE_FADE_MS`), kein seitlicher Versatz.
- Wie im Original (Video vom 2026-11-29 ausgewertet): RAM leuchtet bei PC/IR → MAR erst bei Ankunft der
  Adresse; IR ist beim FETCH leer bis zur Ankunft; Pakete blenden ein/aus (`PACKET_FADE` = 40 % des Wegs);
  Erklärzeile unten blendet ein (`INFO_FADE_END`, Tippen war zu unruhig); CU-Text gelb.
  Bewusst weggelassen: der gelbe TICK-Punkt von CLOCK zum Chip (zu unruhig, Bedeutung unklar).
- CU-Kasten: im Ruhezustand „CONTROL / UNIT“, mit Operation nur „CU“ oben links (wie PC/IR/A/B);
  Operationen (`s.op`) höchstens 9 Zeichen (Spleen 5 px), z. B. `A = A + B`, `M[15] = A`, `A+=M[15]`.
- Abstände zum (aktiv doppelten) Rahmen: Beschriftung oben links `LABEL_DX/DY` = 4, RAM-Markierung
  3 px eingerückt, MAR aktiv nur mit einfachem Rahmen (sonst klebt „MAR“ am Rand), IR-Bits
  „0011 0000“ (Opcode gelb, Operand heller). Geprüft mit vergrößerten Ausschnitten aller Kästen im
  aktiven Zustand (Emulation).
- Aktive Kästen (und ALU): innere Rahmenlinie dunkler als die äußere (`BOX_GLOW_INNER`) = Glow wie im Original.
- „CPU“ in Weiß links unten neben dem Chip (`CPU_LABEL_X/Y`).
- CU-Operation wird wie im Original getippt (Reel: DECODE, SAP-1: T4; fertig nach `CU_TYPE_END`
  der Phase), links bündig an der Position des fertigen zentrierten Texts, mit Schreibmarke.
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
| RGB-LED | 38 (WS2812, bestätigt) | 8 (WS2812, bestätigt) |
| BOOT-Taste | 0 (bestätigt) | 9 (bestätigt) |
| SD-Karte | SDMMC 14/15/16/17/18/21 → `bus_shared = false` | CS 4 / MISO 5, SPI mit LCD geteilt |
| Chip / Speicher | ESP32-S3R8: 16 MB Flash, 8 MB Octal-PSRAM | ESP32-C6, 4 MB Flash |
| Quelle | waveshare.com/wiki/ESP32-S3-LCD-1.47 | waveshare.com/wiki/ESP32-C6-LCD-1.47 |

**LILYGO T-Display-S3** (Pins aus github.com/Xinyuan-LilyGO/T-Display-S3, `pin_config.h`):
Display-Daten D0–D7 = 39, 40, 41, 42, 45, 46, 47, 48; WR 8, RD 9, DC 7, CS 6, RST 5,
Backlight 38, **GPIO 15 = Power-On** (vor `lcd.init()` auf HIGH, sonst bleibt das Display am Akku dunkel),
Tasten 0 (BOOT) und 14 (noch ungenutzt), keine RGB-LED (`LED_PIN = -1`, `led.cpp` überspringt sie).
LovyanGFX `Bus_Parallel8`, 20 MHz, `panel_width` 170, Offset 35 – läuft so am Gerät (vom Nutzer bestätigt, einzelne Werte nicht nachgemessen).
Das Bild bleibt 320×172 (`layout.h`) und wird mit `pushSprite(0, -1)` mittig übertragen:
Zeile 0 und 171 sind laut Emulation (alle Programme, beide Modi, Startbildschirm) immer leer.

Display (beide): ST7789, Controller-RAM 240×320, sichtbar 172×320, SPI2_HOST.
**SPI-DMA:** auf dem C6 aus (`LCD_USE_DMA = false` in `board.h`). Mit LovyanGFX 1.3.1
blieb `pushSprite()` per DMA ab dem Nachmittag des 2026-11-29 bei jedem Start hängen
(Ursache unklar, ohne DMA stabil, ~32 fps). Auf dem S3 an und stabil (~38 fps).
Am S3 per Foto bestätigt: `invert = true`, `rgb_order = false`, Rotation 1 (USB rechts).
Spalten-Offset 34 sieht richtig aus, pixelgenau aber noch nicht mit `display_test` geprüft.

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
- C6: `esp32:esp32:esp32c6:CDCOnBoot=cdc,PartitionScheme=huge_app` (3 MB App ohne OTA: mit WLAN ist die Firmware ~1,27 MB, die Standard-Aufteilung hat nur 1,25 MB)
- S3: `esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB`
- T-Display-S3: `esp32:esp32:lilygo_t_display_s3:USBMode=hwcdc,CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB`
  (esptool erkennt nur „ESP32-S3“ → `.\tools\flash.ps1 -Chip tdisplays3`)
- C3 / C5: `esp32:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=huge_app` bzw. `esp32c5` (4 MB Flash)
- S3-LCD-1.47B: FQBN wie S3 plus `--build-property "compiler.cpp.extra_flags=-D…"`
  (`$script:BoardFlags`, in `build_web.sh` `FLAGS`, in `platformio.ini` `build_flags`); `-Chip esp32s3b`

Installiert: Core `esp32:esp32` 3.3.1, **LovyanGFX 1.3.1** (1.2.7 kompiliert für den
S3 nicht mit Core 3.3.x: `gpio_hal_iomux_func_sel` fehlt in `Bus_RGB.cpp`).
arduino-cli ist nicht im PATH, aber in der Arduino IDE enthalten:
`$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe`
Git liegt unter `C:\Program Files\Git\cmd\git.exe`.

Serial lesen: Port mit DTR an / RTS aus öffnen, dann wird das Board nicht zurückgesetzt.

## Browser-Emulation (`emu/`)
Die Webseite zeigt statt des GIFs die laufende Firmware (WebAssembly, ~80 KB); in README/Doku bleibt das GIF.
- `emu/build.sh` übersetzt `app`, `cpu`, `render`, `seg7`, `led` aus `mini_cpu/` unverändert und
  ersetzt nur `lgfx_config.h`, `board.h` und `<Arduino.h>` durch die Nachbauten aus `emu/`.
  `mini_cpu.ino` (Display, BOOT, Screenshot, FPS) wird nicht gebraucht, `emu/emu.cpp` übernimmt
  seine Rolle. Compiler: Zig
  (`pip install ziglang`, `ZIG="python3 -m ziglang"`), Ziel `wasm32-wasi` als Reactor.
- `emu/lgfx_config.h`: `LGFX_Sprite` mit genau den benutzten Funktionen; Linie, Dreieck, runde
  Rechtecke und Bitmap-Schrift (`FixedBMPfont`) sind aus LovyanGFX 1.3.1 übernommen (pixelgleich).
  **Nutzt `render.cpp` eine neue
  LovyanGFX-Funktion, muss sie hier nachgebaut werden**, sonst bricht der Web-Build ab.
- `emu/emu.cpp`: Exporte für JS (`emu_frame` → `App::update` + RGBA, `emu_key` → `App::onChar`,
  `emu_state` → Zustandsbits für die Knöpfe, `emu_led`, `emu_json` → Zustand wie `/api/state`; für die Weboberfläche außerdem `emu_button`, `emu_lang`, `emu_set_led`, `emu_ext`, `emu_flags`, `emu_follow`), Zeit und Serial-Ausgabe als Importe.
- `web/emu.js`: Canvas, Knöpfe für Pause / Einzelschritt / Nächster Schritt, Programm 1–4,
  Zeitlupe (bewusst schlank: kein BOOT, keine LED, kein Reel/SAP-1-Umschalter); Vollbild wie auf
  der Oszilloskop-Seite per Klick aufs Display oder Knopf unten rechts; im Vollbild keine Knöpfe,
  Pause/Einzelschritt werden beim Öffnen beendet (`window.emuAutoRun`), Zeitlupe bleibt;
  aufklappbare „Serielle Ausgabe“ (`<details>` unter dem Hinweis, als Knopf mit Pfeil > / v gestaltet), „Alle auf-/einklappen“ schaltet
  sie mit (`window.emuConsole`). Rahmen um das Display (2 px + Glow, `box-shadow`) in Farbe und
  Helligkeit der RGB-LED (`emu_led`), ersetzt die LED. Ohne WebAssembly oder bei Ladefehler wird das GIF gezeigt.
- Lokal: `bash emu/build.sh` (→ `web/emu/`, ignoriert), `web/` mit `python -m http.server` ausliefern.

## Weboberfläche auf dem ESP (`web/esp/`, seit 2026-12-26, an den gemeinsamen Standard angeglichen)
- Quelle `web/esp/index.html`; `python3 tools/make_esp_page.py` baut daraus `mini_cpu/web_page.h` (Seite gzip, Raleway und
  **die Browser-Emulation gzip** für das Live-Bild, ~36 KB). Vorher `bash emu/build.sh` (sonst fehlt `web/emu/mini_cpu.wasm`).
  **Nach jeder Änderung an `web/esp/`, `web/lessons.js`, `web/font.woff2`, den Lektionen in `web/index.html` oder am
  Emulationscode (`mini_cpu/` außer `.ino`/`net.*`, `emu/`) ausführen und mitcommitten**; `tools/build_web.sh` prüft mit `--check`
  (vergleicht entpackt, die Emulation aus dem CI-Build) und bricht sonst ab. Die Lektionen kommen aus Kapitel 6–9 von
  `web/index.html` (ohne `.lab` und Play-Knöpfe), die Zuordnung Schritt → Lektion aus `web/lessons.js` (gemeinsam mit `emu.js`).
- WLAN (`net.cpp`): **Hotspot `ESP32-Mini-CPU` immer an** wie beim esp32-textdisplay (Wunsch des Nutzers vom 2026-12-26,
  bewusste Ausnahme vom gemeinsamen Standard: die Mini-CPU braucht kein Internet). Ab Werk offen, optional Passwort 8–63
  (Hotspot startet dann sofort neu), Captive Portal. Zusätzlich optional bis zu 8 Heimnetze in NVS `mc-wifi`, Suche und das
  stärkste zuerst (Ablauf aus DigitalRain `FormulaRain/net.cpp`); kein Heimnetz erreichbar → nach 60 s neu, aber nur wenn
  niemand am Hotspot hängt. **Dreifachklick BOOT** (T-Display-S3 auch **KEY**, GPIO 14) zeigt den WLAN-Infoschirm (`App::showInfo` → `Renderer::drawInfo`, 20 s, jede
  Taste schließt; Sprache aus den Einstellungen). mDNS `mini-cpu.local`. Einstellungen in NVS `mc-cfg` (`Settings` in
  `net.h`: Startprogramm, Reel/SAP-1, Zeitlupe beim Start, Helligkeit Display/LED, Sprache des Infoschirms).
- Webserver in eigenem Task (Kern 0); mit `App` nur über Tasten-Warteschlange, JSON-Kopie und `Settings` (`net::poll` in `loop()`).
- Routen: `/`, `/font.woff2`, `/emu.wasm`, `/api/state` (JSON aus `App::stateJson`, alle 150 ms), `/api/key` (POST `k`: P, T, N, R,
  1–4, M, Z wie Serial), `/api/status`, `/api/scan` (Start, dann `?poll=1`), `/api/wifi` (POST `ssid`/`pw` → `r` ok/invalid/full),
  `/api/wifi/delete`, `/api/appass`, `/api/config` (GET/POST), `/api/defaults`, `/api/log?since=` (Ringpuffer, `net::log`),
  `/api/restart`, `/api/factory`. Passwörter werden nie ausgeliefert. Schalter `WEB_ENABLED` in `config.h`. Serial `W`.
- Seite: Live-Bild (eigene Emulation, folgt dem Board: `emu_ext`, `emu_flags`, `emu_follow` springt nach `prog`/`sap`/`no`,
  sonst `N` je neuem `seq`; Rahmen in LED-Farbe) in der Live-Leiste (sticky, immer dunkel, Phasenwort, Fortschritt, Erklärung in
  ganzen Sätzen – `sentence()`, DE/EN), Knöpfe Nächster Schritt / Automatisch–Anhalten / Zeitlupe; Abschnitte Programm und
  Erklärung (Lektionen, `.now`, „Mitlesen“), Verlauf, Einstellungen, WLAN, Status, Protokoll, Zurücksetzen, dazu „Über diese Seite“ unter Hilfe.
- Demo auf der Projektseite: `site/demo/` (`--demo`), dort ersetzt `web/esp/demo.js` das Board durch die Emulation (gleiche
  API-Namen, Einstellungen/WLAN nur im Speicher) und zeigt Tasten BOOT und KEY (`emu_button`). Am Gerät noch nicht getestet
  (Stand 2026-12-26).

## Screenshots ohne Display
```
.\tools\screenshot.ps1 -Out shot.png                       # Port automatisch
.\tools\screenshot.ps1 -Count 6 -IntervalMs 300 -Out shots\frame.png
.\tools\screenshot.ps1 -Before "TN"                        # Einzelschritt an, einen Schritt weiter
.\tools\compare.ps1 -Reference docs\reference\original_frames_1.jpg -Cell 6 -Shot shot.png -Out cmp.png
```
Protokoll: Board erhält `S`, sendet `#SCREENSHOT w h RGB565BE\n` + w·h·2 Bytes + `\n#END\n`.

**Vorschau-GIF `docs/mini_cpu.gif`:** aus der Emulation, nach sichtbaren Layout-Änderungen neu erzeugen:
`python tools/emu_gif.py` (öffnet den Browser; 33 s ohne Startbildschirm, 20 fps, verlustfrei, nur geänderte Bereiche, liest das
GIF zur Gegenprobe wieder ein). Ohne lokales `web/emu/mini_cpu.wasm` nimmt es die Emulation der Webseite –
also erst pushen und den Workflow abwarten.

GIF direkt vom Board: Zeitlupe (Serial `Z`, 4× langsamer) aufnehmen und in Echtzeit abspielen:
```
.\tools\screenshot.ps1 -Before "RZ" -Count 200 -Out shots\f.png
.\tools\make_gif.ps1 -Frames shots\f_*.png -Out board.gif -TimeScale 0.25
```
Danach die Zeitlupe mit `Z` wieder ausschalten.

## Web-Flasher (GitHub Pages)
- Seite: https://h0lzh0lz.github.io/esp32-mini-cpu/ – `web/index.html` mit ESP Web Tools,
  `web/manifest.json` (Teile je Chip: Bootloader 0x0, Partitionen 0x8000, boot_app0 0xe000,
  App 0x10000; der Browser wählt die Firmware passend zum erkannten Chip).
  Das T-Display-S3 hat einen eigenen Knopf mit `web/manifest-tdisplay-s3.json` (ESP Web Tools wählt
  nur nach Chip und könnte es nicht vom Waveshare-S3 unterscheiden).
- `.github/workflows/web-flasher.yml` baut bei jedem Push auf `main` (Änderungen in `mini_cpu/`, `display_test/`, `emu/`,
  `web/`, GIF) die Browser-Emulation und alle drei Firmwares (C6, S3, T-Display-S3), kompiliert `display_test` für alle drei zur Prüfung mit Core 3.3.1 / LovyanGFX 1.3.1 und veröffentlicht `site/`.
- ESP Web Tools wird **nicht** von unpkg geladen, sondern liegt übersetzt in `web/ewt/` (Fenster folgen
  `<html lang>`). Erzeugt von `tools/ewt-de/build.mjs` (`npm ci && npm run build` in `tools/ewt-de/`),
  Version in `tools/ewt-de/package.json` fest; bei Updates bricht das Skript ab, wenn ein Text fehlt.
- Lokal bauen und testen: `ARDUINO_CLI=… BUILD_PREFIX="$TEMP/" bash tools/build_web.sh`,
  dann `site/` z. B. mit `python -m http.server` auf localhost ausliefern.
- Die Teile + Offsets wurden am C6 per esptool (erase + write) geprüft: Board startet.
- Abschnitte der Seite: 1 Boards, 2 Firmware installieren, 3 Bedienung, 4 Die Bausteine der CPU
  (Hardware-Begriffe mit Farbkästchen), 5 Die Befehle (Befehlsformat, Opcodes, Ablauf), 6–9 je ein Kapitel pro Programm
  („Programm 1: Zweierpotenzen“ …, damit man sie im Seitenmenü findet), 10 Herkunft und Lizenzen. Nummern nur in den
  Überschriften; im Seitenmenü auch keine Zählung („Zweierpotenzen“, nicht „Programm 1: Zweierpotenzen“). Die Abschnitte 4–9 stehen gleich auch in README/README.en (dort ohne Kapitelnummern);
  bei Änderungen am Befehlssatz oder Ablauf mitpflegen.
- Kapitel 6–9, ein Kapitel je Programm (Aufbau wie die Lektionen auf os-visualized.app), jedes mit eigenem mitlaufendem
  Spiegel oben (`.lab`, `canvas.emumirror`, `position: sticky` genau unter der 64 px hohen Titelleiste, zwei Knöpfe
  „Nächster Schritt“ `.labNext` und Umschalter „Automatisch weiter / Anhalten“ `.labRun`). In den Programm-Kapiteln ist die
  Zeitlupe Standard (beide Knöpfe und ▶ schalten sie ein, eigener Zeitlupe-Knopf entfällt); die Emulation oben bleibt
  unverändert. Die Lektion zum laufenden Schritt wird hervorgehoben (`.now`, Überschrift bis zur nächsten Lektion);
  nach „Nächster Schritt“ unter dem Display wird sie ins Bild geholt, im Automatikbetrieb nur markiert. Zuordnung
  Schritt → Lektion in `LESSONS` (`web/emu.js`), der Schritt wird aus der seriellen Ausgabe mitgezählt. Je Kapitel Einleitung, Kernsatz, Listing, Lektionen als `h3` (`#kap<kapitel>-<nr>`) mit je drei Absätzen
  (was passiert, nächster Schritt, Hintergrund), „Merke“-Kasten und Play-Knopf ▶ (nur Symbol mit `aria-label`/`title`,
  44 × 44 px), am Ende eine häufige Frage (`h3.faqh`). **Jedes Programm ist für sich verständlich:** keine Verweise auf
  andere Programme; Programm 2–4 beginnen mit der Lektion „Takt und Adresse“ (Schritt 1).
  ▶ ruft `emuGoto(programm, n)` in `web/emu.js`: Programm neu laden, Zeitlupe an,
  Startbildschirm überspringen, im Einzelschritt bis zum n-ten Schritt vorspulen (`data-go="1,17"`). Die Schrittnummern
  stammen aus der seriellen Ausgabe (Reel-Modus). Programm 1: 1 TICK, 2 PC, 4 DECODE, 5 EXECUTE `A = 1`, 17 `STA 15` IR → MAR,
  24 `ADD 15` IR → MAR, 32 `JMP 1`, 215 OVERFLOW. **Ändert sich der Ablauf in `cpu.cpp`, die Nummern und `LESSONS` neu prüfen.**
- Weitere Schrittnummern (alle Programme zusätzlich 1 TICK): Countdown 3 FETCH, 5 `ADD 14` IR → MAR, 6 RAM → B, 13 OUT, 19 `SUB 15` IR → MAR, 27 `JMP 1`,
  213 OUT 0, 221 OVERFLOW; Zickzack 5, 6, 13, 19, 27 (zweites OUT), 33 `JMP 0`, 39 (zweite Runde), 4291 OVERFLOW;
  Reel 3 FETCH, 11 `B = 3`, 16 DECODE `ADD`, 18 PC + 1, 23 OUT, 29 `JMP 2`, 35 (zweite Runde), 1511 OVERFLOW.
- Fachbegriffe in den Lektionen beim ersten Vorkommen je Lektion ausschreiben, Begriff fett, Abkürzung wie auf dem
  Display dahinter: **Befehlszähler** (PC), **Steuerwerk** (CU) …

## Arbeitsweise
- Kleine Schritte, nach jedem lauffähigen Stand committen und pushen (Commit-Messages auf Deutsch).
- **Doku zweisprachig:** `README.md` (Deutsch) + `README.en.md`, `docs/SAP-1.md` + `docs/SAP-1.en.md`,
  Web-Flasher-Seite mit DE/EN-Umschalter (`data-l="de"` / `data-l="en"`, `?lang=de` / `?lang=en` in der URL
  erzwingt die Sprache; README.md verlinkt mit `?lang=de`, README.en.md mit `?lang=en`). Bei jeder inhaltlichen
  Änderung beide Sprachen anpassen. Code-Kommentare und Serial-Texte bleiben Deutsch.
- GitHub-Repo: `H0LZH0LZ/esp32-mini-cpu` (früher `esp32c6-mini-cpu`, alte Links leiten weiter).
- **Web-Design** wie https://h0lzh0lz.github.io/ESP32_OscilloscopeClock/ (gleiche CSS-Variablen,
  Hell/Dunkel, Kopfleiste mit Versions-Badge, Seitenmenü mit Sprache/Darstellung, aufklappbare
  Abschnitte, Kacheln), aber **Akzent grau** (hell `#5f6368`, dunkel `#a1a1aa`) und **Standard dunkel**
  (ohne gespeicherte Wahl). Schrift Raleway liegt als `web/font.woff2` (variabel, SIL OFL) bei, nichts wird von Google geladen. Touch-Flächen mindestens 44 px.
- **Lizenz:** MIT, © 2026 Christian Holz (`LICENSE`: englischer Text, darunter nicht amtliche deutsche Übersetzung). Abschnitt „Herkunft und Lizenzen“ in
  README/README.en und auf der Webseite (Idee: robochacha.pk, SAP-1: Malvino & Brown,
  LovyanGFX FreeBSD, Raleway OFL 1.1, ESP Web Tools Apache 2.0), Fußzeile „© Christian Holz“.
- Der Nutzer sieht das Display selbst: nach dem Flashen **keine Screenshots aufnehmen** (Wunsch vom 2026-12-07),
  nur kurz über Serial prüfen, dass die Firmware läuft, und bei sichtbaren Änderungen konkret nachfragen.


## Version (gilt für alle ESP-Projekte)
- **Vorne:** `0` = noch nie am Board getestet. Nach dem Test `1` = eigenes Projekt oder `2` = baut auf einem fremden Projekt auf. Umstellen nur, wenn der Nutzer den Test bestätigt hat, die beiden anderen Stellen bleiben dabei. Die Zahl fällt nie zurück, auch wenn später Ungetestetes dazukommt. **Dieses Projekt: `1`** (eigenes Projekt).
- **Mitte:** größere Änderung, also etwas Neues, das man bemerkt (neuer Stil, neue Ansicht, neue Einstellung). Dafür in der Grundversion `FIRMWARE_VERSION` in `mini_cpu/config.h` die mittlere Stelle um eins erhöhen und die letzte auf `0` setzen. Mehrere Neuerungen, die zusammen hochgeladen werden, zählen einmal.
- **Hinten:** kleinere Änderung (Fehler, Aussehen, Texte). `tools/version.py` zählt sie mit jedem Commit an Code oder Webseite selbst hoch. **Nicht von Hand erhöhen.**
- Im Zweifel ist es eine kleinere Änderung.
- **Nummer sichtbar** (Wunsch des Nutzers): Jede Firmware zeigt ihre Nummer an, auf der Webseite des Geräts unter Status und auf dem Display in der WLAN-Info oder beim Einschalten (Mini-CPU: Titel des WLAN-Infoschirms, `infoScreen()` in `net.cpp`). Immer `FIRMWARE_VERSION` benutzen, nie eine Zahl von Hand eintragen.
- Commits des automatischen Baus enthalten „neu gebaut“ und zählen nicht. Diese Worte sonst in keiner Commit-Nachricht verwenden.

## Gemeinsamer Standard (gilt für alle meine ESP-Projekte)

### Hardware: LILYGO T-Display-S3
- ESP32-S3R8, 16 MB Flash, 8 MB PSRAM, 1,9"-LCD ST7789 mit 320×170 Pixeln am 8-Bit-Parallelbus. **Nicht** die AMOLED-, Pro- oder Long-Version.
- Pins:

| Funktion | GPIO |
|---|---|
| Daten D0 bis D7 | 39, 40, 41, 42, 45, 46, 47, 48 |
| WR / RD / DC / CS / RST | 8 / 9 / 7 / 6 / 5 |
| Hintergrundlicht | 38 |
| Display-Strom | 15, muss vor dem Start des Displays HIGH sein |
| Tasten | BOOT = 0, KEY = 14 |
| Akku-Messung | 4 |
| Touch (nur Touch-Version) | SDA 18, SCL 17, INT 16, RST 21 |

- Panel: Breite 170, Offset 35, Farben invertiert, Bustakt 20 MHz. Touch höchstens als Zugabe, alles muss mit den zwei Tasten gehen.

### Meine vorhandenen Projekte als Vorbild
Alle sind öffentlich. Bitte zuerst ansehen und bewährten Code aus den MIT-Projekten übernehmen, statt ihn neu zu erfinden:

| Repository | Was dort abzuschauen ist |
|---|---|
| `H0LZH0LZ/esp32-DigitalRain-Matrix` (MIT) | Schlankster Aufbau: Zeichencode ohne Hardware-Abhängigkeit, derselbe Code als WebAssembly (`emu/`, `tools/build_web.sh`), WLAN mit bis zu 8 Netzen (`FormulaRain/net.*`), Weboberfläche (`web/`, `FormulaRain/web.*`), Demo mit nachgebildeter Schnittstelle (`web/mock-api.js`), LovyanGFX-Konfiguration (`FormulaRain/board.h`, `lgfx_config.h`). Noch nicht am Board getestet. |
| `H0LZH0LZ/esp32-mini-cpu` (MIT) | GitHub Actions für Bau und Veröffentlichung (`.github/workflows/web-flasher.yml`), ESP Web Tools auf Deutsch (`tools/ewt-de/`, `web/ewt/`), Projektseite, Regeln in `CLAUDE.md` |
| `H0LZH0LZ/esp32-textdisplay` | Uhrzeit, Segmentschrift, Demo |
| `H0LZH0LZ/esp32-air-traffic-monitor` (**CC BY-NC-SA 4.0**) | Läuft auf dem Board. Vorbild für Aussehen, Bedienung, Weboberfläche und Projektseite, Protokoll, HTTPS mit Zertifikatsprüfung. **Nur ansehen, keinen Code kopieren:** Er baut auf FlightScnr auf und steht unter dessen Lizenz, die sich nicht mit MIT verträgt. |

Das neue Projekt bleibt trotzdem **eigenständig**: Übernommener Code wird hineinkopiert, es gibt keine Abhängigkeit von einem anderen Repository.

### Firmware
- PlatformIO mit Arduino, feste Versionen. Bewährt sind `espressif32@6.9.0` mit Board `lilygo-t-display-s3` und LovyanGFX 1.3.1.
- Zeichencode vom Rest trennen: Er schreibt in einen RGB565-Bildspeicher (320×170) und kennt weder WLAN noch Arduino. So laufen Board, PC-Tests und Browser-Demo mit demselben Code.
- Netzwerk und Zeichnen dürfen sich nicht blockieren, die Animation muss auch während einer Abfrage flüssig bleiben.
- Schriften mit Umlauten und geglätteten Kanten, nur mit freier Lizenz (z. B. SIL OFL).
- Einstellungen dauerhaft speichern (NVS). Keine Zugangsdaten im Quelltext.
- HTTPS-Zertifikate prüfen, nicht mit `setInsecure()` umgehen.

### Weboberfläche am Gerät
- Ohne bekanntes WLAN öffnet das Gerät ein Setup-WLAN mit Einrichtungsseite unter `http://192.168.4.1` (Ausnahme Mini-CPU: Hotspot immer an, siehe oben). Bis zu 8 Netze speichern, das stärkste nehmen, Suche nach Netzen in Reichweite, optionales Passwort fürs Setup-WLAN.
- Im Heimnetz erreichbar unter einem Namen mit `.local`.
- Live-Bild des Displays, Status, Einstellungen (wirken sofort und werden gespeichert), Protokoll, Zurücksetzen.
- Zugangsdaten werden nie wieder angezeigt. Für Handys optimiert, Tippflächen mindestens 44 px.

### Projektseite (GitHub Pages)
- Adresse `https://h0lzh0lz.github.io/<repository>/`, gleicher Aufbau und gleiches Aussehen wie meine anderen Projektseiten (Code aus `esp32-mini-cpu`): Kopfleiste, Seitenmenü mit Sprache und Darstellung, aufklappbare Abschnitte, Kacheln, hell/dunkel/automatisch, Schrift Raleway.
- Abschnitte: Projekt, Links & Dokumente, Überblick, Hardware, Installation, Bedienung, Technik, Fehlersuche, Herkunft und Lizenzen.
- **Links & Dokumente** in fester Reihenfolge: Demo, GitHub, Schnellstart (PDF), „Installieren“ (Im Browser, Arduino IDE, PlatformIO), „Vorbilder und Quellen“. Die Demo steht nur dort als Kachel, kein eigener Knopf.
- **Schnellstart:** zweiseitige PDFs `docs/Schnellstart.pdf` und `docs/Quick-start.pdf`, Quelle `docs/schnellstart/`, Schrift Raleway. Ändern sich Bedienung oder Einstellungen: Texte dort anpassen und `node tools/make_schnellstart.js` laufen lassen.
- **Querformat ist Standard** (Wunsch des Nutzers): Grundeinstellung, Demo, Bilder und Anleitungen zeigen das Display quer, USB-Buchse rechts, KEY oben, BOOT unten.
- **Projektseite ohne Board** (Wunsch des Nutzers): Die Mini-CPU läuft auf mehreren Boards, darum steht die Anzeige oben ohne gezeichnetes Board, auch im README.
- **Menü der Einstellungsseite in allen Projekten gleich** (Wunsch des Nutzers, nur die Oszi-Uhr darf abweichen): Sprache, Darstellung, dann „Abschnitte“ mit dem Eigenen des Projekts, danach WLAN, Status, Protokoll, Zurücksetzen, zuletzt „Hilfe“ mit dem Link zur Projektseite.
- **WLAN in allen Projekten gleich:** bis zu 8 Netze, das stärkste zuerst; der eigene Hotspot bleibt hier immer an. Kein Neustart nach Änderungen.
- **Mehrere Boards im selben Netz nummerieren sich** (Wunsch des Nutzers). `names.h/.cpp` ist in allen Projekten dieselbe Datei: `<Name>-1.local`, `-2.local` …, auf `<Name>.local` hört das erste. Änderungen daran in alle Projekte übernehmen; der Test liegt in `esp32-DigitalRain-Matrix/tests/names/`.
- **Board zeichnen:** T-Display-S3 wie auf den Produktfotos: Platine schwarz, blau ist nur der Streifen am Display. Die Zeichnung steckt als SVG in `docs/schnellstart/*.html` und als CSS-Hintergrund der Anzeige auf der Projektseite, von dort kopieren.
- **Schnellstart ohne Installationswege:** Schritt 1 verweist nur auf die Links der Projektseite.
- **Links**, die von der Seite wegführen, öffnen einen neuen Tab, Sprünge innerhalb der Seite nicht.
- **Drei Lademöglichkeiten** immer anbieten, in README und Projektseite: im Browser, Arduino IDE, PlatformIO.
- Das ZIP für die Arduino IDE baut `tools/make_arduino.py`. Der Code muss mit Arduino-Core 3.3.x **und** mit dem Core von PlatformIO laufen; GitHub Actions prüft beides.
- **Installation im Browser** mit ESP Web Tools. Bootloader, Partitionen, boot_app0 und Firmware getrennt schreiben (0x0, 0x8000, 0xE000, 0x10000), damit gespeicherte Einstellungen bei einem Update erhalten bleiben.

### Demo-Seite
- Unter `/demo/`: die echte Einstellungsseite des Geräts mit simuliertem Display und den Tasten BOOT und KEY, ohne Board nutzbar.
- Das Display läuft als WebAssembly aus dem unveränderten Zeichencode der Firmware (Zig: `pip install ziglang`, Ziel `wasm32-wasi`).

### Zwei Sprachen
- Deutsch und Englisch für Projektseite, Demo, Weboberfläche, Display-Texte und README (`README.md` und `README.en.md`, gegenseitig verlinkt).
- Umschaltbar im Menü, `?lang=de` und `?lang=en` in der Adresse erzwingen die Sprache. Jede inhaltliche Änderung in beiden Sprachen.
- Code-Kommentare und Commit-Texte auf Deutsch.

### Automatischer Bau und Tests
- GitHub Actions baut bei jedem Push auf `main` Firmware, Demo und Projektseite und veröffentlicht sie.
- Tests am PC ohne Hardware. Vorschaubilder und ein GIF für die README aus dem echten Zeichencode erzeugen.
- Die Webseiten in Chromium prüfen: Handy und Desktop, hell und dunkel, beide Sprachen, keine JavaScript-Fehler.

### Zusammenarbeit
- Antworte auf Deutsch und eher knapp.
- Kleine Schritte: nach jedem lauffähigen Stand committen und mir ein Bild oder die Demo zeigen.
- Ich teste selbst am Board. Schreibe **nie** „am Gerät getestet“, bevor ich es bestätigt habe.
- Dieser Standard kommt in die `CLAUDE.md` des Repositorys, damit er auch in späteren Sitzungen gilt.
- Lizenz MIT, sofern übernommener Code nichts anderes verlangt. Abschnitt „Herkunft und Lizenzen“ mit allen Vorbildern, Bibliotheken, Schriften und Datenquellen.
- Kleine Entscheidungen triffst du selbst und nennst sie kurz. Frage nur, wenn es ohne mich nicht weitergeht.

