# Mini-CPU

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Eine animierte Mini-CPU auf einem 1,47"-Display: Man sieht live, wie ein
SAP-1-artiger Prozessor ein kleines Programm abarbeitet – Takt, Programmzähler,
RAM, Register, ALU und Ausgabe, Schritt für Schritt (TICK → PC → FETCH → DECODE → EXECUTE → PC + 1).

![Animation: Die Mini-CPU rechnet Zweierpotenzen (aus der Emulation, Echtzeit)](docs/mini_cpu.gif)

**[Projektseite mit Installation im Browser](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=de)**

> **Stand:** am Gerät getestet (ESP32-S3-LCD-1.47 und T-Display-S3). Beim ESP32-C6 sind Chip, LED und Taste geprüft, das Display des Testboards ist defekt.

## Funktionen

> Nachbau dieses [Instagram-Reels von robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/),
> angepasst an ein 1,47"-Display im Querformat.

- **Lebendige CPU:** Takt, Programmzähler, RAM, Register, ALU und Ausgabe, mit wandernden Datenpaketen
- **Vier Programme:** Zweierpotenzen, Countdown, Zickzack und das Programm aus dem Reel
- **Zwei Abläufe:** Reel-Modus und SAP-1-Modus mit sechs T-Zuständen, dazu Einzelschritt und Zeitlupe
- **Emulation im Browser:** Die Demo läuft direkt auf der Projektseite, mit demselben Code wie auf dem Board (WebAssembly)
- **[Weboberfläche auf dem Board](#weboberfläche-auf-dem-board):** zeigt das Display live, steuert die CPU vom Handy aus und erklärt jeden Schritt in ganzen Sätzen, mit mitlaufenden Lektionen, Einstellungen und bis zu 8 WLANs
- **[Bausteine](#die-bausteine-der-cpu)** und **[Befehle](#die-befehle)** – was PC, MAR, IR, CU,
  ALU … machen und welche Befehle im RAM stehen können
- **[Hintergrund SAP-1](docs/SAP-1.md)** – T-Zustände und Abweichungen vom Original

<!-- TODO: Foto vom echten Board einfügen, sobald das Ersatz-Display da ist -->
*Foto vom Board folgt.* Weitere Screenshots: [EXECUTE](docs/screenshot_execute.png),
[SAP-1-Modus mit T1–T6](docs/screenshot_sap1.png).

## Hardware

Eines dieser Boards – keine Verkabelung nötig. Die Firmware erkennt beim Kompilieren
am gewählten Arduino-Board, welches Board es ist, und wählt die Pins selbst (`board.h`).

| Board | Chip | Anschluss |
|---|---|---|
| [Waveshare ESP32-S3-LCD-1.47](https://www.waveshare.com/wiki/ESP32-S3-LCD-1.47) | ESP32-S3R8, 16 MB Flash, 8 MB PSRAM | USB-A-Stick |
| [Waveshare ESP32-C6-LCD-1.47](https://www.waveshare.com/wiki/ESP32-C6-LCD-1.47) | ESP32-C6, 4 MB Flash | USB-C |
| [LILYGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) | ESP32-S3R8, 16 MB Flash, 8 MB PSRAM | USB-C |
| [Waveshare ESP32-C3-LCD-1.47](https://docs.waveshare.com/ESP32-C3-LCD-1.47) * | ESP32-C3, 4 MB Flash | USB-C |
| [Waveshare ESP32-C5-LCD-1.47](https://docs.waveshare.com/ESP32-C5-LCD-1.47) * | ESP32-C5, 4 MB Flash | USB-C |
| [Waveshare ESP32-S3-LCD-1.47B](https://docs.waveshare.com/ESP32-S3-LCD-1.47B) * | ESP32-S3R8, 16 MB Flash, 8 MB PSRAM | USB-C |
| [Waveshare ESP32-S3-Touch-LCD-1.47](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.47) * | ESP32-S3R8, 16 MB Flash, 8 MB PSRAM | USB-C |
| [Waveshare ESP32-C6-Touch-LCD-1.47](https://docs.waveshare.com/ESP32-C6-Touch-LCD-1.47) * | ESP32-C6, 8 MB Flash | USB-C |

\* Firmware wird mitgebaut, ist aber noch nicht am Gerät getestet.

Waveshare: 1,47"-Display (172×320; ST7789, bei den Touch-Versionen JD9853 – Touch wird nicht benutzt), microSD, BOOT-Taste,
RGB-LED (nicht beim C3 und den Touch-Versionen). Beim C3 hängen Display-CS, -Reset und Hintergrundlicht an einem I2C-Portexpander.
LILYGO T-Display-S3: 1,9"-Display (ST7789, 170×320, 8-Bit-Parallelbus), zwei Tasten, keine RGB-LED –
die Anzeige ist dieselbe, oben und unten fehlt je eine leere Pixelzeile. **Am Gerät getestet.**

## Installation

**Schnellstart:** zwei Seiten zum Ausdrucken, [Deutsch](docs/Schnellstart.pdf) und [Englisch](docs/Quick-start.pdf)

**Im Browser (am einfachsten):** [Projektseite](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=de#kap2) in Chrome oder Edge am PC öffnen, ohne Arduino-Software. ESP32-S3, -C3, -C5 und -C6
erkennt die Seite selbst. Boards mit gleichem Chip (T-Display-S3, S3-LCD-1.47B, die Touch-Versionen) stehen in der Board-Auswahl einzeln.

**Mit der Arduino IDE:**
| Einstellung | ESP32-S3-LCD-1.47 | ESP32-C6-LCD-1.47 | LILYGO T-Display-S3 |
|---|---|---|---|
| Board | ESP32S3 Dev Module | ESP32C6 Dev Module | LilyGo T-Display-S3 |
| USB CDC On Boot | Enabled | Enabled | Enabled |
| Flash Size | 16MB | (Standard) | (Standard) |
| PSRAM | OPI PSRAM | – | (Standard) |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) | (Standard) | 16M Flash (3MB APP/9.9MB FATFS) |

ESP32-C3/C5-LCD-1.47: Board **ESP32C3 Dev Module** bzw. **ESP32C5 Dev Module**, USB CDC On Boot Enabled,
Partition Scheme **Huge APP**. Für S3-LCD-1.47B, S3-Touch-LCD-1.47 und C6-Touch-LCD-1.47 wie beim S3 bzw. C6 einstellen
und oben in `mini_cpu/board.h` die passende `#define`-Zeile einkommentieren.

Dann `mini_cpu/mini_cpu.ino` öffnen und hochladen. Lässt sich der S3 nicht flashen:
BOOT gedrückt halten, Stick einstecken, BOOT loslassen.

**Mit PlatformIO:** Repository klonen, dann je nach Board
```
pio run -e t-display-s3 -t upload   # LILYGO T-Display-S3
pio run -e esp32-s3-lcd -t upload   # Waveshare ESP32-S3-LCD-1.47
pio run -e esp32-c6-lcd -t upload   # Waveshare ESP32-C6-LCD-1.47
pio run -e esp32-c3-lcd -t upload   # Waveshare ESP32-C3-LCD-1.47
pio run -e esp32-c5-lcd -t upload   # Waveshare ESP32-C5-LCD-1.47
pio run -e esp32-s3-lcd-b -t upload # Waveshare ESP32-S3-LCD-1.47B
pio run -e esp32-s3-touch -t upload # Waveshare ESP32-S3-Touch-LCD-1.47
pio run -e esp32-c6-touch -t upload # Waveshare ESP32-C6-Touch-LCD-1.47
```

**Mit PowerShell (Windows, erkennt das Board selbst):** Board einstecken, dann im Repo-Ordner
```
.\tools\flash.ps1
```
Das Skript findet den Port, erkennt per esptool ESP32-S3, -C3, -C5 oder -C6 und baut mit
den passenden Einstellungen. Für Boards mit gleichem Chip `-Chip` angeben: `tdisplays3` (LILYGO T-Display-S3),
`esp32s3b` (S3-LCD-1.47B), `esp32s3touch`, `esp32c6touch`, z. B. `.\tools\flash.ps1 -Chip tdisplays3`. Meldet Windows „Ausführung von Skripts ist deaktiviert“:
```
powershell -ExecutionPolicy Bypass -File .\tools\flash.ps1
```

## Bedienung

| Aktion | BOOT-Taste | Serial (115200 Baud) |
|---|---|---|
| Pause / Weiter | kurz drücken | `P` |
| Programm wechseln | doppelt klicken | `1` – `4` |
| Einzelschritt-Modus an/aus | lang drücken (0,7–2 s, wirkt beim Loslassen) | `T` |
| Nächster Schritt (im Einzelschritt-Modus) | kurz drücken | `N` |
| Ablauf Reel ↔ SAP-1 (T1–T6) | – | `M` |
| CPU neu starten | – | `R` |
| Screenshot | – | `S` (siehe `tools/screenshot.ps1`) |
| Zeitlupe (4× langsamer) an/aus | sehr lang drücken (ab 2 s) | `Z` |
| WLAN-Infoschirm (Hotspot, Passwort, Adressen) | dreimal kurz drücken (T-Display-S3: auch KEY) | – |
| WLAN-Zustand und Adresse der Weboberfläche | – | `W` |

Im **Reel-Modus** (Standard) läuft jeder Befehl wie im Vorbild ab:
TICK → PC → FETCH → DECODE → EXECUTE → PC + 1 (bzw. JUMP). Befehle mit RAM-Adresse
haben mehrere EXECUTE-Teilschritte. Der **SAP-1-Modus** zeigt die echte Reihenfolge
mit sechs T-Zuständen (T1 PC → MAR, T2 PC + 1, T3 RAM → IR, T4–T6 Ausführung).

Beim Programmwechsel nennt der Startbildschirm Nummer und Name des Programms. Danach steht die
Nummer (P1–P4) unten rechts, in der Farbe der aktuellen Phase.

In beiden Modi zeigt die CLOCK-Zeile die Kästchen **T1…T6**. Im Reel-Modus leuchtet
jeweils der T-Zustand, dem die Phase beim echten SAP-1 entspricht (PC = T1, FETCH = T3,
EXECUTE = T4–T6, PC + 1 = T2). Man sieht so, dass das Reel die Reihenfolge umstellt.
Bei TICK und DECODE leuchtet keins, weil es diese Schritte beim SAP-1 nicht gibt.

Beim Einschalten und bei jedem Programmwechsel zeigt das Display zwei Sekunden lang den
Startbildschirm „ESP32 MINI CPU“ mit Ladebalken. Beim Phasenwechsel blendet das Phasenwort unten links
an fester Stelle über (das alte verblasst, das neue wird heller).

Die RGB-LED blitzt bei jedem Takt in der Farbe der Phase auf: im Automatikbetrieb
einmal und gedimmt, im Einzelschritt und in der Zeitlupe als Doppelschlag („lub-dub“). Auf der seriellen
Konsole erscheint jede Phase, z. B.
`[T1 PC      ] PC sends addr 03     | PC=03 MAR=03 A=4 B=2 OUT=4 IR=6F`.

### Weboberfläche auf dem Board

Das Board bringt eine eigene Webseite mit. Sie zeigt das Display live, steuert die CPU vom Handy aus (Nächster Schritt,
Automatisch/Anhalten, Zeitlupe, Programm, Reel/SAP-1) und erklärt jeden Schritt in ganzen Sätzen. Dazu kommen der Verlauf
der letzten Schritte und die Lektionen zum laufenden Programm: Die Lektion zum aktuellen Schritt ist hinterlegt und scrollt
in Zeitlupe und im Einzelschritt von selbst ins Bild (**Mitlesen**). Außerdem:

- **Einstellungen** – Startprogramm, Ablauf (Reel/SAP-1) und Zeitlupe beim Einschalten, Helligkeit von Display und
  RGB-LED, Sprache des WLAN-Infoschirms. Wirken sofort und bleiben gespeichert.
- **WLAN** – bis zu 8 Heimnetze (das stärkste wird genommen), Netzsuche, Löschen, Passwort für den Hotspot.
- **Status**, **Protokoll** (Meldungen wie in der seriellen Konsole) und **Zurücksetzen** (Einstellungen, Neustart,
  alles löschen).

1. Das Board spannt immer seinen eigenen Hotspot **ESP32-Mini-CPU** auf (ab Werk ohne Passwort, wie beim
   [Textdisplay](https://github.com/H0LZH0LZ/esp32-textdisplay)). Handy damit verbinden – die Seite öffnet sich von
   selbst (sonst **http://192.168.4.1**). Internet braucht die Mini-CPU nicht.
2. Optional unter **WLAN** das Heimnetz eintragen. Dann bleibt das Handy im Heimnetz und erreicht die Seite unter
   **http://mini-cpu.local**; der Hotspot bleibt trotzdem an.
   Mehrere Boards im selben Netz nummerieren sich selbst: Das erste heißt `mini-cpu-1.local`, das zweite `mini-cpu-2.local`. Auf `mini-cpu.local` hört das erste.
3. **Dreimal kurz BOOT** (beim T-Display-S3 auch **KEY**) zeigt Hotspot, Passwort, Adressen und IP auf dem Display.
   Jede Taste schließt den Infoschirm. Die Adresse steht auch in der seriellen Konsole (Befehl `W`).

Passwörter der Heimnetze bleiben auf dem Board und werden nie angezeigt. Die Seite lädt nichts aus dem Internet; das
Live-Bild zeichnet eine kleine Emulation im Browser, die dem Board Schritt für Schritt folgt.

[Demo der Weboberfläche](https://h0lzh0lz.github.io/esp32-mini-cpu/demo/?lang=de) – dort antwortet statt des Boards
die Browser-Emulation. Ein- und ausschalten lässt sich das WLAN in `mini_cpu/config.h` (`WEB_ENABLED`).

## Die Bausteine der CPU

Die Mini-CPU ist ein kompletter kleiner Rechner mit 8 Bit. Jeder Kasten auf dem Display ist ein
Baustein mit einer festen Aufgabe und einer festen Farbe. Leuchtet er, ist er gerade an der Arbeit.

| Kürzel | Name | Aufgabe |
|---|---|---|
| CPU | Central Processing Unit, Prozessor | Alles im weißen Rahmen mit den Pins: Steuerwerk, Register und Rechenwerk zusammen |
| CLOCK | Takt | Der Herzschlag: Mit jeder Taktflanke geht die CPU einen Schritt weiter. Die Welle oben zeigt die letzten Takte, T1–T6 den aktuellen Schritt im Befehl |
| PC | Program Counter, Befehlszähler | Merkt sich die Adresse des nächsten Befehls im RAM und zählt danach eins weiter (0–15). Ein Sprung (`JMP`) setzt ihn neu |
| MAR | Memory Address Register, Adressregister | Hält die Adresse, an der der RAM gerade gelesen oder beschrieben wird |
| RAM | Random Access Memory, Arbeitsspeicher | 16 Zellen mit je 8 Bit für Programm und Daten; angezeigt werden nur die belegten Zellen |
| IR | Instruction Register, Befehlsregister | Hält den Befehl, der gerade ausgeführt wird: oben als Text, unten als Bitmuster |
| CU | Control Unit, Steuerwerk | Liest den Opcode im IR und schaltet Schritt für Schritt die richtigen Bausteine ein |
| A | Register A | Speichert einen Wert (8 Bit) für die Rechnung in der ALU; wird mit `LDA` geladen |
| B | Register B | Speichert einen Wert (8 Bit) für die Rechnung in der ALU; wird mit `LDB` oder bei `ADD addr` / `SUB addr` aus dem RAM geladen |
| ALU | Arithmetic Logic Unit, Rechenwerk | Rechnet mit A und B; die Mini-CPU kann addieren und subtrahieren (Anzeige + oder −), das Ergebnis geht zurück nach A |
| OUT | Output Register, Ausgaberegister | Zeigt einen Wert nach außen, als Zahl und als Bitmuster |
| ADDR / DATA | Adressbus / Datenbus | Leitungen zwischen CPU und RAM: auf ADDR die Adresse, auf DATA der Inhalt |

Die bunten Kästchen, die über die Leitungen wandern, sind Datenpakete: Sie zeigen, welcher
Wert gerade von wo nach wo kopiert wird.

## Die Befehle

Ein Programm ist eine Folge von Befehlen im RAM, ab Adresse 0. Jeder Befehl ist ein Byte:
```
0001 0101     = LDA 5
│    └─ Operand: womit? (Zahl oder Adresse 0–15) → 5
└────── Opcode:  was?                           → LDA
```

| Befehl | Opcode | Wirkung |
|---|---|---|
| `NOP` | 0000 | Nichts tun |
| `LDA n` | 0001 | A = n (Zahl 0–15 direkt laden) |
| `LDB n` | 0010 | B = n |
| `ADD` | 0011 | A = A + B |
| `OUT` | 0100 | OUT = A (Wert anzeigen) |
| `JMP n` | 0101 | PC = n – als Nächstes geht es bei Adresse n weiter |
| `STA addr` | 0110 | RAM[addr] = A (A im Speicher ablegen) |
| `ADD addr` | 0111 | B = RAM[addr], dann A = A + B |
| `SUB addr` | 1000 | B = RAM[addr], dann A = A − B |

Neben Befehlen kann der RAM auch reine **Daten** enthalten, im Display hellblau als
`F =  16` (Adresse F, Wert 16). `STA` schreibt solche Zellen, `ADD addr` und
`SUB addr` lesen sie.

**So läuft jeder Befehl ab:** Der PC schickt seine Adresse in den MAR (PC), der RAM liefert den
Befehl ins IR (FETCH), die CU liest den Opcode (DECODE) und führt ihn in einem bis drei Schritten
aus (EXECUTE). Dann zeigt der PC auf den nächsten Befehl (PC + 1) oder auf das Sprungziel (JUMP).
Alle Werte haben 8 Bit (0–255); wird ein Ergebnis größer oder kleiner als 0, zeigt das Display OVERFLOW und startet
neu. Wie sich das vom echten SAP-1 unterscheidet: [docs/SAP-1.md](docs/SAP-1.md).

## Programm 1: Zweierpotenzen

Ein Prozessor arbeitet ein Programm nicht auf einmal ab, sondern in vielen kleinen, immer gleichen Schritten. Hier verfolgst du das Programm „Zweierpotenzen“ Befehl für Befehl: wie die CPU einen Befehl holt, entschlüsselt und ausführt. Das Programm steht links im Arbeitsspeicher (`LDA 1`, `OUT`, `STA 15`, `ADD 15`, `JMP 1`). Es rechnet 1, 2, 4, 8 … und zeigt jede Zahl rechts in der Ausgabe an.

**Jeder Befehl durchläuft dieselbe Runde: Takt, Adresse, Holen, Entschlüsseln, Ausführen, Weiterzählen. Nur das Ausführen hängt vom Befehl ab.**

```
0  LDA 1     ; A = 1
1  OUT       ; Ausgabe
2  STA 15    ; RAM[15] = A
3  ADD 15    ; B = RAM[15], A = A + B  → A verdoppelt sich
4  JMP 1
F  0         ; Datenzelle
```

*Ausprobieren:* Auf der [Webseite](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=de#kap6) springt der Play-Knopf ▶ in der laufenden Emulation an die Stelle jeder Lektion. Am Board über Serial: `1` lädt das Programm, `T` schaltet den Einzelschritt ein, `N` geht einen Schritt weiter.

### 01 Takt

Die CPU tut nichts von selbst. Erst eine steigende Taktflanke (**TICK**) startet den nächsten Schritt. Oben rollt die Taktwelle (CLOCK), ein kleiner weißer Pfeil markiert die aktuelle Flanke.

Links daneben zeigen **T1–T6** die Taktschritte eines Befehls (T-Zustände): In welchem Takt des Befehls die CPU gerade ist. Bei TICK bleibt die Anzeige leer. Drücke „Nächster Schritt“: Jeder Druck ist genau ein Schritt.

Warum überhaupt ein Takt? In der CPU arbeiten viele Bausteine gleichzeitig, und ihre Signale brauchen unterschiedlich lange über die Leitungen. Der Takt sorgt dafür, dass alle im selben Moment umschalten: Erst wenn die Signale stabil sind, übernimmt jedes Register mit der nächsten Flanke seinen neuen Wert. So kommt nichts durcheinander.

> **Merke:** Normal dauert ein Schritt 500 ms, ein Befehl also rund 3 Sekunden – in der Zeitlupe viermal so lang. Ein echter Prozessor schafft Milliarden Takte pro Sekunde – der Ablauf ist derselbe.

### 02 Holen

Der **Befehlszähler** (PC, Program Counter, cyan) steht auf 00: Der nächste Befehl liegt im **Arbeitsspeicher** (RAM) an Adresse 0. Der PC schickt diese Adresse über den **Adressbus** (ADDR) in das **Adressregister** (MAR, Memory Address Register). Sobald sie ankommt, markiert der RAM die Zelle 0.

Nächster Schritt – **FETCH** (holen): Der Inhalt der Zelle, `LDA 1`, wandert über den **Datenbus** (DATA) in das **Befehlsregister** (IR, Instruction Register). Dort steht er auch als Bitmuster `0001 0001`.

Achte auf die Farben: Die Leitung, über die gerade etwas wandert, leuchtet in der Farbe der Phase. Das kleine Kästchen darauf ist das Datenpaket, es trägt den Wert. Bausteine, die gerade nichts zu tun haben, sind abgedunkelt. Beim Holen bleibt das Befehlsregister leer, bis das Paket ankommt.

> **Merke:** Der Arbeitsspeicher unterscheidet nicht zwischen Befehl und Zahl. Was im Befehlsregister landet, wird als Befehl gelesen.

### 03 Entschlüsseln

**DECODE** (entschlüsseln): Das **Steuerwerk** (CU, Control Unit, orange) liest die oberen vier Bits im Befehlsregister (IR), den **Opcode** (Befehlscode) `0001`. Daraus weiß es: `LDA` (Load A), also „lade eine Zahl in Register A“.

Die unteren vier Bits, der **Operand** `0001`, sagen, womit: mit der Zahl 1. Im Steuerwerk erscheint die Operation `A = 1`.

Mit 4 Bit für den Opcode kennt die Mini-CPU bis zu 16 Befehle, neun davon sind belegt (Kapitel 5). Die anderen 4 Bit reichen für Zahlen und Adressen von 0 bis 15 – deshalb hat der Arbeitsspeicher genau 16 Zellen.

> **Merke:** Das Steuerwerk rechnet nicht selbst. Es entscheidet nur, welche Bausteine in den nächsten Schritten zusammenarbeiten.

### 04 Ausführen

**EXECUTE** (ausführen): Der Operand 1 geht vom Befehlsregister (IR) über den internen Bus in **Register A** (Akkumulator, Zwischenspeicher fürs Rechnen). A zeigt jetzt 1.

Nächster Schritt – **PC + 1**: Der Befehlszähler (PC) springt von 00 auf 01. Damit ist der erste Befehl fertig, und die Runde beginnt mit `OUT` (Ausgabe) von vorn.

Bei `LDA` reicht ein einziger Ausführungsschritt (T4). Andere Befehle brauchen zwei oder drei, das zeigen gleich `STA` und `ADD`. Der nächste Befehl, `OUT`, kopiert A in die **Ausgabe** (OUT): Die große Ziffer rechts zeigt dann 1, darunter das Bitmuster `0000 0001`.

> **Merke:** Hier zählt der Befehlszähler wie im Instagram-Vorbild erst am Ende hoch. Im echten SAP-1 (am Board: Serial `M`) passiert das schon in T2, direkt nach der Adresse.

### 05 Speichern

Der dritte Befehl, `STA 15` (Store A: speichere A an Adresse 15), braucht zwei Ausführungsschritte. Zuerst geht die Adresse 15 vom Befehlsregister (IR) in das **Adressregister** (MAR) – an der inneren Chipkante hoch.

Nächster Schritt: Der Wert aus Register A wandert in den Arbeitsspeicher (RAM), in Zelle F (hexadezimal für 15). Die hellblaue Datenzelle zeigt danach `F = 1`.

Bisher stand im Arbeitsspeicher nur das Programm. Mit `STA` legt die CPU dort einen eigenen Wert ab, den sie später wieder lesen kann. Register sind schnell, aber es gibt nur wenige; der Arbeitsspeicher hat viele Zellen. Echte Programme schieben deshalb ständig Werte zwischen beiden hin und her.

> **Merke:** Ein Adressbefehl nutzt das Adressregister zweimal: erst um den Befehl zu holen, dann für die Daten.

### 06 Rechnen

`ADD 15` (addiere den Wert an Adresse 15) holt zuerst den Wert aus Zelle F: Adresse ins Adressregister (MAR), dann `RAM[15] → B`, also vom Arbeitsspeicher in Register B. Jetzt steht in A und in B je eine 1.

Im dritten Ausführungsschritt (T6) schicken A und B ihre Werte in das **Rechenwerk** (ALU, Arithmetic Logic Unit). Es zeigt „+“, und das Ergebnis 2 geht grün zurück nach A.

Das Rechenwerk hat keinen eigenen Speicher: Es rechnet immer mit dem, was gerade in A und B steht, und das Ergebnis landet wieder in A. Darum heißt A auch Akkumulator („Sammler“) – dort sammelt sich das Ergebnis Runde für Runde.

> **Merke:** Der Trick des Programms: A wird in F abgelegt und dann zu sich selbst addiert. So verdoppelt sich A in jeder Runde: 1, 2, 4, 8 …

### 07 Springen

`JMP 1` (Jump: springe zu Adresse 1) schreibt den Operanden 1 direkt in den **Befehlszähler** (PC) (Paket cyan). Statt PC + 1 folgt **JUMP**, mit einem Schild über dem PC.

Nächster Schritt: Der Takt holt jetzt wieder `OUT` aus Zelle 1 statt eines Befehls aus Zelle 5. Das Programm läuft als Schleife.

Ohne Sprung würde der Befehlszähler einfach weiterzählen und an Adresse 5 weitermachen, wo kein Befehl mehr steht (eine leere Zelle gilt als `NOP`, „tu nichts“). Mit `JMP 1` entsteht eine Schleife aus `OUT`, `STA`, `ADD` und `JMP`: Jede Runde verdoppelt A und gibt das Ergebnis aus – 1, 2, 4, 8 … bis 128.

> **Merke:** Ein Sprung ist nichts anderes als ein neuer Wert im Befehlszähler. Mehr braucht eine Schleife nicht.

### Häufige Frage: Warum zeigt die Ausgabe (OUT) nach 128 wieder 1?

Ein Register mit 8 Bit kann 2⁸ = 256 verschiedene Werte speichern, also 0 bis 255. 128 + 128 = 256 passt nicht mehr hinein. Das Rechenwerk (ALU) meldet **OVERFLOW** (Überlauf), Register A wird 0, und das Programm beginnt von vorn. Echte Prozessoren merken sich den Überlauf in einem Übertrags-Bit (Carry) und rechnen weiter; die Mini-CPU startet zur Anschauung neu.

## Programm 2: Countdown

Der Countdown zählt von 100 in Zehnerschritten bis 0 herunter, eine Runde dauert knapp zwei Minuten. Dabei zeigt er, wie die CPU Zahlen aus dem Speicher holt, die zu groß für einen Befehl sind, wie sie subtrahiert und was passiert, wenn ein Ergebnis unter null fällt.

**Große Zahlen liegen im Speicher, nicht im Befehl – die CPU holt sie über das Adressregister.**

```
0  ADD 14    ; A = 0 + 100
1  OUT       ; Ausgabe
2  SUB 15    ; A = A - 10
3  JMP 1
E  100       ; Datenzelle
F  10        ; Datenzelle
```

*Ausprobieren:* Auf der [Webseite](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=de#kap7) springt der Play-Knopf ▶ in der laufenden Emulation an die Stelle jeder Lektion. Am Board über Serial: `2` lädt das Programm, `T` schaltet den Einzelschritt ein, `N` geht einen Schritt weiter.

### 01 Takt und Adresse

Die CPU arbeitet im Takt: Jede steigende Taktflanke (**TICK**) startet den nächsten Schritt, oben rollt die Taktwelle (CLOCK). Links daneben zeigen **T1–T6** die Taktschritte eines Befehls (T-Zustände). Drücke „Nächster Schritt“: Jeder Druck ist genau ein Schritt.

Im nächsten Schritt schickt der **Befehlszähler** (PC, cyan) die Adresse 00 über den **Adressbus** (ADDR) in das **Adressregister** (MAR). Der **Arbeitsspeicher** (RAM) markiert daraufhin Zelle 0, dort steht der erste Befehl: `ADD 14`.

Jeder Befehl durchläuft dieselbe Runde: Takt, Adresse, Holen (FETCH) in das **Befehlsregister** (IR), Entschlüsseln (DECODE) durch das **Steuerwerk** (CU), Ausführen (EXECUTE) und Weiterzählen (PC + 1). Nur das Ausführen hängt vom Befehl ab – darum geht es in den folgenden Lektionen.

> **Merke:** Normal dauert ein Schritt 500 ms, in der Zeitlupe viermal so lang. Ein echter Prozessor schafft Milliarden Takte pro Sekunde – der Ablauf ist derselbe.

### 02 Großer Startwert

Der erste Befehl ist `ADD 14` (addiere den Wert an Adresse 14). Beim Holen (FETCH) wandert er aus dem **Arbeitsspeicher** (RAM) über den **Datenbus** (DATA) in das **Befehlsregister** (IR). Dort steht er als Bitmuster `0111 1110`: Opcode `0111` für „addiere aus dem Speicher“, Operand `1110` = 14.

Warum nicht einfach `LDA 100`? Der Operand hat nur 4 Bit, also höchstens 15. Die 100 passt nicht in den Befehl. Deshalb steht sie in der Datenzelle E (hexadezimal für 14), unten in der Speicherliste.

Register A ist zu Beginn 0. Addiert man die 100 dazu, steht danach 100 in A – derselbe Effekt wie ein Ladebefehl, nur über den Umweg Speicher. Solche Kniffe sind typisch, wenn ein Befehlssatz klein ist.

> **Merke:** Zahlen über 15 kommen immer aus dem Arbeitsspeicher – im Befehl selbst sind nur 4 Bit frei.

### 03 Adresse für die Daten

Nach dem Entschlüsseln (DECODE) im **Steuerwerk** (CU) beginnt die Ausführung. Erster Teilschritt (T4): Der Operand 14 geht vom **Befehlsregister** (IR) in das **Adressregister** (MAR) – auf dem Display an der inneren Chipkante hoch.

Sobald die Adresse ankommt, markiert der **Arbeitsspeicher** (RAM) die Zelle E. Eben zeigte das Adressregister noch auf den Befehl an Adresse 00, jetzt zeigt es auf die Daten.

Das Adressregister ist das Nadelöhr zum Speicher: Nur die Zelle, deren Adresse darin steht, kann gelesen oder beschrieben werden. Darum braucht jeder Zugriff auf Daten zuerst einen eigenen Schritt, der die Adresse dorthin bringt.

> **Merke:** Ein Adressbefehl nutzt das Adressregister zweimal: erst um den Befehl zu holen, dann für die Daten.

### 04 Holen und rechnen

T5: Die 100 wandert aus Zelle E über den **Datenbus** (DATA) in **Register B**. B ist hier nur ein Zwischenspeicher: Das **Rechenwerk** (ALU) kann ausschließlich mit A und B rechnen, nicht direkt mit dem Speicher.

Nächster Schritt – T6: A und B schicken ihre Werte in das Rechenwerk. Es zeigt „+“ und rechnet 0 + 100, das Ergebnis geht grün zurück in Register A.

Achte auf die Register: Bis das Datenpaket ankommt, zeigen sie noch den alten Wert, danach blitzt der neue kurz auf. So siehst du genau, in welchem Moment sich ein Wert ändert.

> **Merke:** Drei Ausführungsschritte für eine Addition: Adresse setzen, Wert holen, rechnen. Mit einem Direktwert wäre es nur einer.

### 05 Ausgabe

Nach **PC + 1** steht der **Befehlszähler** (PC) auf 01, der nächste Befehl ist `OUT`. Er kopiert den Wert aus Register A in das **Ausgaberegister** (OUT), das Paket ist gelb.

Die große Ziffer rechts zeigt jetzt 100, darunter das Bitmuster `0110 0100`. 100 = 64 + 32 + 4: Genau an diesen Stellen stehen die Einsen.

`OUT` braucht keinen Operanden und nur einen Ausführungsschritt (T4). Das Ausgaberegister behält seinen Wert, bis der nächste `OUT` kommt – auch wenn A sich inzwischen ändert. So rechnet die CPU weiter, während die Anzeige stehen bleibt.

> **Merke:** Das Ausgaberegister ist die Verbindung zur Außenwelt. Bei einem echten Computer hängt dort zum Beispiel ein Bildschirm oder eine Schnittstelle.

### 06 Subtrahieren

Der dritte Befehl, `SUB 15` (subtrahiere den Wert an Adresse 15), läuft zuerst genauso ab wie `ADD 14`: Adresse 15 in das **Adressregister** (MAR), dann die 10 aus Zelle F in Register B.

Nur im dritten Ausführungsschritt (T6) ist etwas anders: Das **Rechenwerk** (ALU) zeigt „−“ und rechnet A − B = 100 − 10 = 90.

Woher weiß das Rechenwerk, ob es addieren oder subtrahieren soll? Das **Steuerwerk** (CU) hat es beim Entschlüsseln am Opcode erkannt: `0111` heißt addieren, `1000` subtrahieren. Es schaltet das Rechenwerk entsprechend um.

> **Merke:** Ein Rechenwerk beherrscht mehrere Rechenarten. Welche gerade gilt, bestimmt das Steuerwerk anhand des Opcodes.

### 07 Die Schleife

`JMP 1` (springe zu Adresse 1) schreibt die 1 in den **Befehlszähler** (PC), das Paket ist cyan. Statt PC + 1 folgt **JUMP**, mit einem Schild über dem PC.

Der nächste Befehl ist damit wieder `OUT` an Adresse 1, nicht `ADD 14` an Adresse 0. Die Schleife besteht nur aus `OUT`, `SUB 15` und `JMP 1`: ausgeben, 10 abziehen, zurück.

`ADD 14` läuft deshalb nur ein einziges Mal, ganz am Anfang. Man nennt das Initialisierung: Startwerte setzen, bevor die eigentliche Arbeit in der Schleife beginnt. Eine Runde dauert 20 Schritte, also 10 Sekunden; nach zehn Runden ist die 0 erreicht.

> **Merke:** Das Sprungziel entscheidet, was zur Schleife gehört. Alles davor läuft nur einmal.

### 08 Unter null

Nach der Ausgabe 0 zieht `SUB 15` noch einmal 10 ab. Das Ergebnis wäre −10, aber negative Zahlen kennt die Mini-CPU nicht – ihr Bereich ist 0 bis 255. Das **Rechenwerk** (ALU) meldet **OVERFLOW** (Überlauf).

In Register A steht dabei 246. Die 8 Bit „laufen rückwärts über“ wie ein Kilometerzähler, der unter 000 zurückgedreht wird: 256 − 10 = 246.

Nächster Schritt: Die Mini-CPU setzt alles zurück – Befehlszähler, Register und Ausgabe stehen wieder auf 0 –, und der Countdown beginnt von vorn mit `ADD 14`.

> **Merke:** Echte Prozessoren nutzen genau diesen Umlauf für negative Zahlen (Zweierkomplement): Das Bitmuster von 246 steht dort für −10.

### Häufige Frage: Warum hält der Countdown nicht einfach bei 0 an?

Dafür bräuchte die CPU einen bedingten Sprung, etwa „springe, wenn A null ist“. Die Mini-CPU kennt nur den unbedingten `JMP`, der immer springt. Auch das Vorbild SAP-1 hat keinen bedingten Sprung; erst sein Nachfolger SAP-2 bringt Befehle wie `JZ` (jump if zero) mit. Hier übernimmt der Überlauf die Rolle des Endes.

## Programm 3: Zickzack +4/−2

Abwechselnd plus 4 und minus 2: Die Ausgabe zeigt 4, 2, 6, 4, 8, 6 … und steigt so pro Runde um 2. Dabei zeigt es zwei Datenzellen, zwei Ausgaben pro Runde und einen Sprung ganz an den Anfang.

**Eine Schleife kann mehrere Rechnungen enthalten – die CPU arbeitet sie einfach der Reihe nach ab.**

```
0  ADD 14    ; A = A + 4
1  OUT       ; Ausgabe
2  SUB 15    ; A = A - 2
3  OUT       ; Ausgabe
4  JMP 0
E  4         ; Datenzelle
F  2         ; Datenzelle
```

*Ausprobieren:* Auf der [Webseite](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=de#kap8) springt der Play-Knopf ▶ in der laufenden Emulation an die Stelle jeder Lektion. Am Board über Serial: `3` lädt das Programm, `T` schaltet den Einzelschritt ein, `N` geht einen Schritt weiter.

### 01 Takt und Adresse

Die CPU arbeitet im Takt: Jede steigende Taktflanke (**TICK**) startet den nächsten Schritt, oben rollt die Taktwelle (CLOCK). Links daneben zeigen **T1–T6** die Taktschritte eines Befehls (T-Zustände). Drücke „Nächster Schritt“: Jeder Druck ist genau ein Schritt.

Im nächsten Schritt schickt der **Befehlszähler** (PC, cyan) die Adresse 00 über den **Adressbus** (ADDR) in das **Adressregister** (MAR). Der **Arbeitsspeicher** (RAM) markiert daraufhin Zelle 0, dort steht der erste Befehl: `ADD 14`.

Jeder Befehl durchläuft dieselbe Runde: Takt, Adresse, Holen (FETCH) in das **Befehlsregister** (IR), Entschlüsseln (DECODE) durch das **Steuerwerk** (CU), Ausführen (EXECUTE) und Weiterzählen (PC + 1). Nur das Ausführen hängt vom Befehl ab – darum geht es in den folgenden Lektionen.

> **Merke:** Normal dauert ein Schritt 500 ms, in der Zeitlupe viermal so lang. Ein echter Prozessor schafft Milliarden Takte pro Sekunde – der Ablauf ist derselbe.

### 02 Plus vier

Der erste Befehl ist `ADD 14` (addiere den Wert an Adresse 14). Nach Holen und Entschlüsseln geht der Operand 14 vom **Befehlsregister** (IR) in das **Adressregister** (MAR); im **Arbeitsspeicher** (RAM) leuchtet die Datenzelle E.

Dort steht die 4. Sie wandert über den Datenbus in Register B, und das **Rechenwerk** (ALU) rechnet 0 + 4. Register A zeigt jetzt 4.

Jede Rechnung mit dem Speicher braucht drei Ausführungsschritte (T4–T6): Adresse setzen, Wert holen, rechnen. Dass gerade 4 dazukommt, liegt allein an der Zahl in der Datenzelle – mit einer anderen Zahl verhielte sich das Programm ganz anders.

> **Merke:** Daten und Programm sind getrennt: Ändert man nur die Zahl in Zelle E, ändert sich die Schrittweite, ohne einen Befehl anzufassen.

### 03 Erste Ausgabe

`OUT` kopiert Register A in das **Ausgaberegister** (OUT): Die große Ziffer zeigt 4, darunter `0000 0100`.

Vorher hat der **Befehlszähler** (PC) mit PC + 1 auf 01 weitergezählt. Danach zählt er auf 02 – dort wartet schon die Subtraktion.

Achte auf das Bitmuster: Jede Zahl hat genau eine Darstellung aus Nullen und Einsen. In `0000 0100` steht die 1 an der dritten Stelle von rechts, und die steht für 2² = 4.

> **Merke:** Jede Stelle im Bitmuster ist eine Zweierpotenz: 1, 2, 4, 8, 16, 32, 64, 128. Zählt man die Stellen mit einer 1 zusammen, erhält man die Zahl.

### 04 Minus zwei

`SUB 15` (subtrahiere den Wert an Adresse 15) schickt die Adresse 15 in das **Adressregister** (MAR). Diesmal leuchtet im **Arbeitsspeicher** (RAM) die Zelle F, nicht E.

Die 2 wandert in Register B, das **Rechenwerk** (ALU) zeigt „−“ und rechnet 4 − 2 = 2.

Register B hält immer den Wert, der zuletzt aus dem Speicher geholt wurde: mal 4, mal 2. Es wird bei jedem Adressbefehl überschrieben – ein Arbeitsregister, das nichts dauerhaft aufbewahrt.

> **Merke:** Das Adressregister zeigt bei jedem Speicherzugriff, welche Zelle gerade gemeint ist – für Befehle wie für Daten.

### 05 Zweite Ausgabe

Der vierte Befehl ist noch einmal `OUT`: Das **Ausgaberegister** (OUT) zeigt jetzt 2.

Ein Programm darf denselben Befehl mehrmals enthalten. Hier steht `OUT` an Adresse 1 und an Adresse 3, damit beide Zwischenergebnisse sichtbar werden – nach dem Plus und nach dem Minus.

Ohne die zweite Ausgabe sähe man nur 4, 6, 8 … – die Subtraktion fände zwar statt, bliebe aber unsichtbar. Was ein Programm nach außen zeigt, hängt allein davon ab, wo `OUT` steht.

> **Merke:** Rechnen und Anzeigen sind getrennte Schritte. Die CPU zeigt nur, was ein OUT-Befehl ausdrücklich ausgibt.

### 06 Zurück zum Anfang

`JMP 0` (springe zu Adresse 0) setzt den **Befehlszähler** (PC) auf 0, das Paket ist cyan. Statt PC + 1 folgt **JUMP**.

Damit gehört auch der erste Befehl zur Schleife: Jede Runde beginnt wieder mit `ADD 14`. Startwerte müssen nicht gesetzt werden, denn Register A beginnt ohnehin bei 0.

Eine Runde hat fünf Befehle und 34 Schritte, das sind 17 Sekunden. Die beiden Adressbefehle brauchen je 8 Schritte, `OUT` und `JMP` je 6.

> **Merke:** Wohin ein Sprung zeigt, bestimmt, welche Befehle sich wiederholen – und welche nur einmal am Anfang laufen.

### 07 Zweite Runde

Wieder `ADD 14`: Adresse 14 in das **Adressregister** (MAR), die 4 in Register B. Aber diesmal steht in Register A schon 2, vom Ende der ersten Runde.

Das **Rechenwerk** (ALU) rechnet 2 + 4 = 6. Danach folgen die Ausgaben 6 und 4, in der dritten Runde 8 und 6.

Pro Runde +4 − 2 = +2: Die Ausgabe springt hin und her, steigt aber insgesamt langsam an. Register A ist das Gedächtnis des Programms – es trägt das Ergebnis von einer Runde in die nächste.

> **Merke:** Eine Schleife wiederholt dieselben Befehle, aber nicht dieselben Werte: Was sich ändert, steckt in den Registern.

### 08 Überlauf nach 36 Minuten

In Runde 127 steht 252 in A. `ADD 14` ergibt 256, das passt nicht in 8 Bit. Das **Rechenwerk** (ALU) meldet **OVERFLOW** (Überlauf), A wird 256 − 256 = 0.

Danach setzt die Mini-CPU alles zurück und beginnt von vorn. Bei 34 Schritten zu je 500 ms pro Runde dauert das rund 36 Minuten – der Play-Knopf spult direkt dorthin.

Der Überlauf passiert beim Plus, nicht beim Minus. Die höchste Ausgabe ist 254 in Runde 126; danach zieht `SUB 15` noch 2 ab, und erst das nächste Plus läuft über.

> **Merke:** Je kleiner der Zuwachs pro Runde, desto länger dauert es bis zum Überlauf – die Grenze von 255 bleibt dieselbe.

### Häufige Frage: Warum stehen 4 und 2 im Speicher und nicht direkt im Befehl?

Die Mini-CPU kennt Direktwerte nur beim Laden (`LDA`, `LDB`), nicht beim Rechnen: `ADD` und `SUB` mit Operand holen den Wert immer aus dem Speicher. Mit `LDB 4` und `ADD` ginge es auch, kostet aber einen Befehl mehr pro Rechnung. Der Befehlssatz ist bewusst klein, denn jeder neue Befehl braucht einen eigenen Opcode und eigene Schritte im Steuerwerk.

## Programm 4: Das Programm aus dem Reel

Zeile für Zeile das Programm aus dem Instagram-Video, das die Idee zu diesem Projekt gab: Die Ausgabe zählt in Dreierschritten 8, 11, 14 … 254. Es kommt ganz ohne Datenzellen aus, alle Zahlen stehen direkt in den Befehlen.

**Kleine Zahlen dürfen im Befehl selbst stehen – das spart den Weg über den Speicher.**

```
0  LDA 5     ; A = 5
1  LDB 3     ; B = 3
2  ADD       ; A = A + B
3  OUT       ; Ausgabe = A
4  JMP 2
```

*Ausprobieren:* Auf der [Webseite](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=de#kap9) springt der Play-Knopf ▶ in der laufenden Emulation an die Stelle jeder Lektion. Am Board über Serial: `4` lädt das Programm, `T` schaltet den Einzelschritt ein, `N` geht einen Schritt weiter.

### 01 Takt und Adresse

Die CPU arbeitet im Takt: Jede steigende Taktflanke (**TICK**) startet den nächsten Schritt, oben rollt die Taktwelle (CLOCK). Links daneben zeigen **T1–T6** die Taktschritte eines Befehls (T-Zustände). Drücke „Nächster Schritt“: Jeder Druck ist genau ein Schritt.

Im nächsten Schritt schickt der **Befehlszähler** (PC, cyan) die Adresse 00 über den **Adressbus** (ADDR) in das **Adressregister** (MAR). Der **Arbeitsspeicher** (RAM) markiert daraufhin Zelle 0, dort steht der erste Befehl: `LDA 5`.

Jeder Befehl durchläuft dieselbe Runde: Takt, Adresse, Holen (FETCH) in das **Befehlsregister** (IR), Entschlüsseln (DECODE) durch das **Steuerwerk** (CU), Ausführen (EXECUTE) und Weiterzählen (PC + 1). Nur das Ausführen hängt vom Befehl ab – darum geht es in den folgenden Lektionen.

> **Merke:** Normal dauert ein Schritt 500 ms, in der Zeitlupe viermal so lang. Ein echter Prozessor schafft Milliarden Takte pro Sekunde – der Ablauf ist derselbe.

### 02 Direktwert laden

Der erste Befehl ist `LDA 5` (Load A: lade 5 in Register A). Beim Holen (FETCH) wandert er über den **Datenbus** (DATA) in das **Befehlsregister** (IR) und steht dort als `0001 0101`: Opcode `0001` für LDA, Operand `0101` = 5.

Nach dem Entschlüsseln im **Steuerwerk** (CU) folgt ein einziger Ausführungsschritt (T4): Die 5 geht vom Befehlsregister über den internen Bus direkt in **Register A**.

Das **Adressregister** (MAR) wird dabei nur zum Holen des Befehls gebraucht, nicht für die Daten. Die Zahl reist im Befehl mit.

> **Merke:** Ein Wert, der im Befehl selbst steht, heißt Direktwert (englisch immediate). Er spart den Speicherzugriff.

### 03 Zweites Register

`LDB 3` (Load B) funktioniert genauso, nur mit Register B als Ziel: Opcode `0010`, Operand `0011`. B zeigt jetzt 3.

Oft dient B nur als Zwischenspeicher für Werte aus dem **Arbeitsspeicher** (RAM). Hier wird es gezielt geladen und behält die 3 bis zum Ende.

Direktwerte haben eine Grenze: Der Operand hat 4 Bit, also gehen nur Zahlen von 0 bis 15. Größere Zahlen müssen aus dem Arbeitsspeicher kommen.

> **Merke:** Zwei Ladebefehle, zwei Register: Jetzt liegen beide Zahlen bereit, mit denen das Rechenwerk arbeitet.

### 04 Addieren ohne Adresse

`ADD` (Opcode `0011`) hat keinen Operanden, im **Befehlsregister** (IR) steht `0011 0000`. Beim Entschlüsseln (DECODE) tippt das **Steuerwerk** (CU) die Operation `A = A + B`.

Nächster Schritt – T4: A und B schicken ihre Werte in das **Rechenwerk** (ALU). Es zeigt „+“, und das Ergebnis 8 geht grün zurück nach A.

Nur ein Ausführungsschritt: Der Wert muss nicht erst aus dem Speicher geholt werden, er liegt schon in B. Eine Addition mit Speicheradresse wie `ADD 15` braucht drei – Adresse setzen, Wert holen, rechnen.

> **Merke:** Rechnen mit Registern ist schneller als Rechnen mit dem Speicher. Darum halten echte Prozessoren häufig benutzte Werte in Registern.

### 05 Ausgabe

`OUT` kopiert Register A in das **Ausgaberegister** (OUT): Die große Ziffer zeigt 8, darunter `0000 1000`.

Das Paket ist gelb, in der Farbe des Ausgaberegisters. Jeder Baustein hat seine feste Farbe – Speicher, Adressregister und Ausgabe gelb, Befehlszähler cyan, Register violett –, und wer gerade nichts tut, ist abgedunkelt.

Danach zählt der **Befehlszähler** (PC) mit PC + 1 auf 04 weiter. Dort steht der Sprung.

> **Merke:** Das Ausgaberegister behält seinen Wert, bis der nächste OUT-Befehl kommt.

### 06 Sprung zu ADD

`JMP 2` (springe zu Adresse 2) schreibt die 2 in den **Befehlszähler** (PC). Statt PC + 1 folgt **JUMP**, mit einem Schild über dem PC.

Die beiden Ladebefehle an Adresse 0 und 1 laufen also nur einmal. Die Schleife besteht aus `ADD`, `OUT` und `JMP 2` – drei Befehle, 18 Schritte, 9 Sekunden pro Runde.

Man nennt das Initialisierung: Startwerte setzen, bevor die eigentliche Arbeit in der Schleife beginnt. Hier geben zwei Befehle den Registern A und B ihre Startwerte.

> **Merke:** Ein Sprung ist nichts anderes als ein neuer Wert im Befehlszähler.

### 07 Zweite Runde

Wieder `ADD`: Register A hat jetzt 8, Register B noch immer 3. Das **Rechenwerk** (ALU) rechnet 8 + 3 = 11.

B wird nie überschrieben, also kommt in jeder Runde genau 3 dazu: 8, 11, 14, 17 … Die Ausgabe zählt in Dreierschritten.

Um das Programm zu verstehen, reicht es, die Register zu verfolgen: A ist der Zähler, B die Schrittweite. Mit `LDB 1` würde das Programm in Einerschritten zählen.

> **Merke:** Gleiche Befehle, andere Startwerte – anderes Verhalten. Die Befehle legen fest, wie gerechnet wird, die Werte, womit.

### 08 Überlauf bei 257

Nach 254 wäre 257 dran, das passt nicht in 8 Bit. Das **Rechenwerk** (ALU) meldet **OVERFLOW** (Überlauf), A wird zu 257 − 256 = 1.

Danach setzt die Mini-CPU alles zurück und beginnt mit `LDA 5` von vorn. Bis dahin vergehen 83 Runden, gut zwölf Minuten – der Play-Knopf spult direkt dorthin.

Ein Überlauf ist kein Rechenfehler, sondern eine Grenze der Breite: Mit 16 Bit ginge es bis 65 535, mit 32 Bit bis gut vier Milliarden.

> **Merke:** Jedes Register hat eine feste Breite. Was darüber hinausgeht, geht verloren – oder wird, wie hier, als Überlauf gemeldet.

### Häufige Frage: Warum zählt der Befehlszähler erst am Ende hoch?

So zeigt es das Instagram-Video, und so läuft es hier im Standard (Reel-Modus). Im echten SAP-1 zählt der Befehlszähler schon in T2 hoch, direkt nachdem er seine Adresse abgegeben hat – während der Befehl noch geholt wird. Ein Sprung überschreibt den erhöhten Wert dann einfach. Am Board schaltet Serial `M` zwischen beiden Abläufen um; die Webseite zeigt nur den Reel-Modus.

## Hintergrund

Die Mini-CPU basiert auf dem **SAP-1** („Simple-As-Possible“) aus Malvino & Browns
Lehrbuch *Digital Computer Electronics*, bekannt durch Ben Eaters 8-Bit-Steckbrett-Rechner.
Aufbau, Befehlszyklus, Unterschiede zum Original und Quellen: [docs/SAP-1.md](docs/SAP-1.md).

## Selbst bauen

### Software

- Arduino IDE oder arduino-cli
- Board-Paket „esp32 by Espressif Systems“ ≥ 3.0 (getestet mit 3.3.1)
- Bibliothek [LovyanGFX](https://github.com/lovyan03/LovyanGFX) ≥ 1.3 (ältere Versionen
  kompilieren für den ESP32-S3 nicht mit Core 3.3)

### Inhalt

| Ordner | Zweck |
|---|---|
| `display_test/` | Hardware-Check: Farben, Ausrichtung, Rand-Offset, LED |
| `mini_cpu/` | Die CPU-Animation |
| `tools/flash.ps1` | Kompilieren + Flashen, erkennt Port und Chip automatisch |
| `tools/screenshot.ps1` | Holt das aktuelle Bild per USB vom Board als PNG |
| `tools/emu_gif.py` | Erzeugt das Vorschau-GIF aus der Browser-Emulation, ohne Board |
| `tools/make_gif.ps1` | Macht aus Screenshots vom Board ein animiertes GIF |
| `web/`, `tools/build_web.sh` | Web-Flasher-Seite; GitHub Actions baut und veröffentlicht sie bei jedem Push |
| `emu/` | Browser-Emulation: übersetzt den Firmware-Code nach WebAssembly (Nachbau der benutzten LovyanGFX-/Arduino-Funktionen) |
| `tools/ewt-de/` | Baut ESP Web Tools mit deutschen Texten nach `web/ewt/` |
| `tools/compare.ps1` | Legt einen Frame aus dem Original-Reel neben einen Screenshot |

### Anpassen

- **Programme:** `mini_cpu/program.h` – Befehle `LDA n`, `LDB n` (Wert direkt), `ADD`
  (A + B), `ADD addr` (B = RAM[addr], A = A + B), `SUB addr` (A = A − B), `STA addr`, `OUT`, `JMP n`, `NOP`;
  Datenzellen mit `DAT(adresse, wert)`
- **Tempo:** `PHASE_MS` in `mini_cpu/config.h` (Standard 0,5 s pro Phase)
- **Start:** `DEFAULT_PROGRAM` und `DEFAULT_MODE` in `mini_cpu/config.h`
- **Überlauf:** `RESTART_ON_OVERFLOW` in `mini_cpu/config.h`

### Version

Die erste Stelle zeigt den Stand: `0` noch nicht am Board getestet, `1` getestet, `2` getestet und auf einem fremden Projekt aufgebaut. Die mittlere zählt größere Änderungen, die letzte kleinere. Diese zählt von selbst: Jeder Commit mit einer Änderung an Code oder Webseite erhöht sie um eins, reine Text- und Doku-Änderungen nicht. Für eine größere Änderung setzt man die Grundversion `FIRMWARE_VERSION` in `mini_cpu/config.h` von Hand, zum Beispiel auf `1.3.0`. `python3 tools/version.py` zeigt die aktuelle Nummer.

## Herkunft und Lizenzen

### Lizenz
**MIT-Lizenz**, © 2026 Christian Holz (Datei [`LICENSE`](LICENSE), englischer Text mit deutscher Übersetzung).

> Nutzen, ändern und weitergeben ist erlaubt, auch kommerziell – der Copyright-Hinweis muss erhalten bleiben.

### Idee und Vorbild
- **Idee:** [Instagram-Reel von robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/) – vielen Dank!
  Diese Version ist komplett neu geschrieben.
- **CPU:** der **SAP-1** aus *Digital Computer Electronics* von Malvino & Brown.

### Verwendete Komponenten
| Komponente | Verwendung | Lizenz |
|---|---|---|
| LovyanGFX | Grafikbibliothek in der Firmware; Zeichenfunktionen auch in der Browser-Emulation | FreeBSD |
| Spleen (Frederic Cambus) | Pixelschrift auf dem Display (5×8 und 8×16) | BSD-2-Clause (`mini_cpu/LICENSE.Spleen`) |
| Raleway | Schrift der Web-Flasher-Seite | SIL Open Font License 1.1 |
| ESP Web Tools | Installation im Browser (Web-Flasher, um deutsche Texte ergänzt) | Apache License 2.0 |

© Christian Holz
