# esp32-mini-cpu

🇩🇪 **Deutsch** · 🇬🇧 [English](README.en.md)

Eine animierte Mini-CPU auf einem 1,47"-Display: Man sieht live, wie ein
SAP-1-artiger Prozessor ein kleines Programm abarbeitet – Takt, Programmzähler,
RAM, Register, ALU und Ausgabe, Schritt für Schritt (TICK → PC → FETCH → DECODE → EXECUTE → PC + 1).

> Nachbau dieses [Instagram-Reels von robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/),
> angepasst an ein 1,47"-Display im Querformat.

![Animation: Die Mini-CPU rechnet Zweierpotenzen (aus der Emulation, Echtzeit)](docs/mini_cpu.gif)

### Links & Dokumente
- **[Projektseite](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=de)** – Überblick und komplette
  Dokumentation im Browser, mit der laufenden CPU zum Ausprobieren
- **[Ohne Board ausprobieren](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=de)** – die Firmware läuft
  als Emulation auf der Projektseite (WebAssembly, derselbe Code wie auf dem Board): Pause,
  Einzelschritt, Nächster Schritt, Zeitlupe, Programmwahl und Vollbild per Klick aufs Display
- **[Firmware installieren](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=de#kap2)** – direkt im Browser
  auf das Board schreiben (Chrome/Edge am PC), ohne Arduino-Software · erkennt ESP32-S3 und
  ESP32-C6 selbst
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

Waveshare: 1,47"-Display (ST7789, 172×320), RGB-LED, microSD, BOOT-Taste.
LILYGO T-Display-S3: 1,9"-Display (ST7789, 170×320, 8-Bit-Parallelbus), zwei Tasten, keine RGB-LED –
die Anzeige ist dieselbe, oben und unten fehlt je eine leere Pixelzeile. **Noch nicht am Gerät getestet.**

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
| `tools/emu_gif.py` | Erzeugt das Vorschau-GIF aus der Browser-Emulation, ohne Board |
| `tools/make_gif.ps1` | Macht aus Screenshots vom Board ein animiertes GIF |
| `web/`, `tools/build_web.sh` | Web-Flasher-Seite; GitHub Actions baut und veröffentlicht sie bei jedem Push |
| `emu/` | Browser-Emulation: übersetzt den Firmware-Code nach WebAssembly (Nachbau der benutzten LovyanGFX-/Arduino-Funktionen) |
| `tools/ewt-de/` | Baut ESP Web Tools mit deutschen Texten nach `web/ewt/` |
| `tools/compare.ps1` | Legt einen Frame aus dem Original-Reel neben einen Screenshot |

## Schnellstart
**Mit PowerShell (empfohlen):** Board einstecken, dann im Repo-Ordner
```
.\tools\flash.ps1
```
Das Skript findet den Port, erkennt per esptool ESP32-S3 oder ESP32-C6 und baut mit
den passenden Einstellungen. Das LILYGO T-Display-S3 hat denselben Chip wie der Waveshare-S3,
dafür `.\tools\flash.ps1 -Chip tdisplays3` verwenden. Meldet Windows „Ausführung von Skripts ist deaktiviert“:
```
powershell -ExecutionPolicy Bypass -File .\tools\flash.ps1
```

**Mit der Arduino IDE:**
| Einstellung | ESP32-S3-LCD-1.47 | ESP32-C6-LCD-1.47 | LILYGO T-Display-S3 |
|---|---|---|---|
| Board | ESP32S3 Dev Module | ESP32C6 Dev Module | LilyGo T-Display-S3 |
| USB CDC On Boot | Enabled | Enabled | Enabled |
| Flash Size | 16MB | (Standard) | (Standard) |
| PSRAM | OPI PSRAM | – | (Standard) |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) | (Standard) | 16M Flash (3MB APP/9.9MB FATFS) |

Dann `mini_cpu/mini_cpu.ino` öffnen und hochladen. Lässt sich der S3 nicht flashen:
BOOT gedrückt halten, Stick einstecken, BOOT loslassen.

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

## Anpassen
- **Programme:** `mini_cpu/program.h` – Befehle `LDA n`, `LDB n` (Wert direkt), `ADD`
  (A + B), `ADD addr` (B = RAM[addr], A = A + B), `SUB addr` (A = A − B), `STA addr`, `OUT`, `JMP n`, `NOP`;
  Datenzellen mit `DAT(adresse, wert)`
- **Tempo:** `PHASE_MS` in `mini_cpu/config.h` (Standard 0,5 s pro Phase)
- **Start:** `DEFAULT_PROGRAM` und `DEFAULT_MODE` in `mini_cpu/config.h`
- **Überlauf:** `RESTART_ON_OVERFLOW` in `mini_cpu/config.h`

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

## Schritt für Schritt

Ein Prozessor arbeitet ein Programm nicht auf einmal ab, sondern in vielen kleinen, immer gleichen Schritten. Hier verfolgst du das Programm „Zweierpotenzen“ Befehl für Befehl: wie die CPU einen Befehl holt, entschlüsselt und ausführt. Das Programm steht links im Arbeitsspeicher (`LDA 1`, `OUT`, `STA 15`, `ADD 15`, `JMP 1`). Es rechnet 1, 2, 4, 8 … und zeigt jede Zahl rechts in der Ausgabe an.
**Jeder Befehl durchläuft dieselbe Runde: Takt, Adresse, Holen, Entschlüsseln, Ausführen, Weiterzählen. Nur das Ausführen hängt vom Befehl ab.**

*Ausprobieren:* Auf der [Webseite](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=de#kap6) springt der Play-Knopf ▶ („Ausprobieren“) in der laufenden Emulation genau an diese Stelle. Am Board über Serial: `1` lädt das Programm, `T` schaltet den Einzelschritt ein, `N` geht einen Schritt weiter.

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


## Programme der Mini-CPU

Vier Programme liegen fertig im Speicher, jedes zeigt etwas anderes. Umschalten am Board: Doppelklick auf BOOT oder Serial `1`–`4`. Auf der [Webseite](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=de#kap7) springen Play-Knöpfe ▶ in der laufenden Emulation an die Stellen der Lektionen.

### 1 – Zweierpotenzen (Standard)

Das Standardprogramm verdoppelt A in jeder Runde und gibt das Ergebnis aus: 1, 2, 4 … 128. Im Bitmuster der Ausgabe wandert dabei eine einzelne 1 nach links (`0000 0001`, `0000 0010`, `0000 0100` …) – Verdoppeln heißt im Binärsystem, alle Bits eine Stelle nach links zu schieben. 128 + 128 passt nicht mehr in 8 Bit, dann folgt OVERFLOW (Überlauf) und ein Neustart. Jeder Befehl dieses Programms ist in Kapitel 6 Schritt für Schritt erklärt.

```
0  LDA 1     ; A = 1
1  OUT       ; Ausgabe
2  STA 15    ; RAM[15] = A
3  ADD 15    ; B = RAM[15], A = A + B  → A verdoppelt sich
4  JMP 1
F  0         ; Datenzelle
```

### 2 – Countdown

Zählt von 100 in Zehnerschritten bis 0 herunter, eine Runde dauert knapp zwei Minuten. Neu gegenüber den Zweierpotenzen: ein Startwert aus dem Arbeitsspeicher, Subtraktion und ein Überlauf nach unten.

```
0  ADD 14    ; A = 0 + 100
1  OUT       ; Ausgabe
2  SUB 15    ; A = A - 10
3  JMP 1
E  100       ; Datenzelle
F  10        ; Datenzelle
```

#### 01 Startwert aus dem Speicher

Register A beginnt bei 0. `LDA 100` geht nicht: Im Befehl ist nur Platz für einen 4-Bit-Operanden, also höchstens 15. Deshalb steht die 100 in der Datenzelle E (hexadezimal für 14), und das Programm beginnt mit `ADD 14` (addiere den Wert an Adresse 14).

Achte auf das **Adressregister** (MAR): Es bekommt die Adresse 14, dann wandert die 100 über den Datenbus in Register B, und das **Rechenwerk** (ALU) rechnet 0 + 100. Ab jetzt steht 100 in A.

> **Merke:** Zahlen über 15 kommen immer aus dem Arbeitsspeicher – im Befehl selbst sind nur 4 Bit frei.

#### 02 Subtrahieren

`SUB 15` (subtrahiere den Wert an Adresse 15) holt die 10 aus Zelle F in Register B. Im dritten Ausführungsschritt (T6) rechnet das Rechenwerk (ALU) A − B, dort steht jetzt „−“ statt „+“.

Danach springt `JMP 1` zurück zu `OUT`: Die Ausgabe zeigt 100, 90, 80 … 10, 0. Die Schleife besteht nur aus drei Befehlen, `ADD 14` läuft nur einmal am Anfang.

> **Merke:** Welche Rechnung das Rechenwerk ausführt, entscheidet das **Steuerwerk** (CU) anhand des Opcodes: `0111` heißt addieren, `1000` subtrahieren.

#### 03 Unter null

Nach 0 wäre das nächste Ergebnis −10. Negative Zahlen kennt die Mini-CPU nicht, ihr Bereich ist 0 bis 255: Das Rechenwerk (ALU) meldet **OVERFLOW** (Überlauf), und das Programm beginnt von vorn.

In Register A steht dabei 246. Die 8 Bit „laufen rückwärts über“ wie ein Kilometerzähler, der unter 000 zurückgedreht wird: 256 − 10 = 246.

> **Merke:** Echte Prozessoren nutzen genau diesen Umlauf für negative Zahlen (Zweierkomplement): Das Bitmuster von 246 steht dort für −10.

### 3 – Zickzack +4/−2

Abwechselnd plus 4 und minus 2: Die Ausgabe zeigt 4, 2, 6, 4, 8, 6 … und steigt so pro Runde um 2. Erst nach rund 36 Minuten erreicht sie 255 und läuft über.

```
0  ADD 14    ; A = A + 4
1  OUT       ; Ausgabe
2  SUB 15    ; A = A - 2
3  OUT       ; Ausgabe
4  JMP 0
E  4         ; Datenzelle
F  2         ; Datenzelle
```

#### 01 Zwei Datenzellen

`ADD 14` liest die 4 aus Zelle E, `SUB 15` die 2 aus Zelle F. Das **Adressregister** (MAR) springt also in jeder Runde zwischen 14 und 15 hin und her, und im Arbeitsspeicher (RAM) leuchtet abwechselnd die eine oder die andere Datenzelle.

Im **Rechenwerk** (ALU) wechseln sich „+“ und „−“ ab. Register B hält immer den Wert, der zuletzt aus dem Speicher geholt wurde: mal 4, mal 2.

> **Merke:** Das Adressregister zeigt bei jedem Speicherzugriff, welche Zelle gerade gemeint ist – für Befehle wie für Daten.

#### 02 Zurück zum Anfang

Die Schleife hat zwei `OUT`-Befehle, einen nach dem Plus und einen nach dem Minus. So erscheinen beide Zwischenergebnisse in der Ausgabe.

`JMP 0` (springe zu Adresse 0) setzt den **Befehlszähler** (PC) auf 0. Anders als beim Countdown gehört der erste Befehl hier zur Schleife: Jede Runde beginnt wieder mit `ADD 14`.

> **Merke:** Wohin ein Sprung zeigt, bestimmt, welche Befehle sich wiederholen – und welche nur einmal am Anfang laufen.

### 4 – Das Programm aus dem Reel

Zeile für Zeile das Programm aus dem Instagram-Video: Die Ausgabe zählt in Dreierschritten 8, 11, 14 … 254. Es kommt ganz ohne Datenzellen aus.

```
0  LDA 5     ; A = 5
1  LDB 3     ; B = 3
2  ADD       ; A = A + B
3  OUT       ; Ausgabe = A
4  JMP 2
```

#### 01 Zwei Register laden

`LDA 5` und `LDB 3` (Load A, Load B) laden ihre Zahl direkt aus dem Operanden in Register A bzw. B. Der Wert wandert dabei vom **Befehlsregister** (IR) über den internen Bus, ohne Umweg über den Arbeitsspeicher.

Das geht nur mit kleinen Zahlen von 0 bis 15, weil der Operand 4 Bit hat. Dafür braucht jeder Ladebefehl nur einen Ausführungsschritt.

> **Merke:** Ein Wert, der im Befehl selbst steht, heißt **Direktwert** (englisch immediate). Er spart den Speicherzugriff.

#### 02 Addieren ohne Adresse

`ADD` (Opcode `0011`) hat keinen Operanden: Es rechnet mit dem, was schon in A und B steht. Darum gibt es nur einen Ausführungsschritt (T4), und das **Adressregister** (MAR) bleibt unbeteiligt.

B behält die 3 für immer, A wächst in jeder Runde um 3. `JMP 2` springt zurück zu `ADD`, die beiden Ladebefehle laufen nur einmal.

> **Merke:** Vergleiche mit `ADD 15` aus den Zweierpotenzen: drei Ausführungsschritte statt einem, weil der Wert dort erst aus dem Speicher geholt werden muss.

#### 03 Überlauf bei 257

Nach 254 wäre 257 dran, das passt nicht in 8 Bit. Das **Rechenwerk** (ALU) meldet **OVERFLOW** (Überlauf), A wird zu 257 − 256 = 1, und das Programm beginnt von vorn.

Bis dahin vergehen über 80 Runden, gut zwölf Minuten. Der Play-Knopf spult direkt dorthin.

> **Merke:** Ein Überlauf ist kein Rechenfehler, sondern eine Grenze der Breite: Mit 16 Bit ginge es bis 65 535.

## Hintergrund
Die Mini-CPU basiert auf dem **SAP-1** („Simple-As-Possible“) aus Malvino & Browns
Lehrbuch *Digital Computer Electronics*, bekannt durch Ben Eaters 8-Bit-Steckbrett-Rechner.
Aufbau, Befehlszyklus, Unterschiede zum Original und Quellen: [docs/SAP-1.md](docs/SAP-1.md).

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
| Raleway | Schrift der Web-Flasher-Seite (über Google Fonts) | SIL Open Font License 1.1 |
| ESP Web Tools | Installation im Browser (Web-Flasher, um deutsche Texte ergänzt) | Apache License 2.0 |

© Christian Holz
