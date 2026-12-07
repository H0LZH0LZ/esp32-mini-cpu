# Hintergrund: Der SAP-1 und unsere Mini-CPU

🇩🇪 **Deutsch** · 🇬🇧 [English](SAP-1.en.md)

Die Animation auf dem Display ist an den **SAP-1** angelehnt, den
„Simple-As-Possible“-Computer. Dieses Dokument erklärt, woher er kommt, wie er
funktioniert und an welchen Stellen unsere Mini-CPU bewusst abweicht.

## Herkunft

Der SAP stammt aus dem Lehrbuch *Digital Computer Electronics* von
Albert Paul Malvino und Jerald A. Brown (3. Auflage 1993, McGraw-Hill;
die erste Auflage erschien bereits 1977). Er dient dort als Lehrbeispiel dafür,
wie man komplexe digitale Systeme aufbaut und analysiert. Das Buch entwickelt
drei Generationen nacheinander:

| Version | Kurz |
|---|---|
| **SAP-1** | Minimaler Rechner: 16 Byte RAM, wenige Befehle, keine Sprünge |
| **SAP-2** | Mehr Befehle, Sprünge, Ein-/Ausgabe – Turing-vollständig |
| **SAP-3** | Befehlssatz angelehnt an Intel 8080/8085 und aufwärtskompatibel dazu |

Alle SAP-Befehle sind eine Teilmenge des 8080/8085-Befehlssatzes.

Bekannt geworden ist der SAP-1 vor allem durch **Ben Eater**, der auf YouTube
einen 8-Bit-SAP-Rechner auf Steckbrettern aus 74xx-Logikchips Schritt für
Schritt aufbaut und erklärt. Sein Entwurf ist um Sprünge und weitere Befehle
erweitert und damit Turing-vollständig. Unzählige Nachbauten in Hardware,
FPGA/Verilog/VHDL und Software gehen auf ihn zurück.

## Aufbau des SAP-1

Der SAP-1 ist ein **busorientierter** Rechner: Alle Bausteine hängen an einem
gemeinsamen 8-Bit-Bus. Jeder Baustein darf nur dann auf den Bus schreiben, wenn
die Steuerung es erlaubt (Tri-State-Treiber).

| Baustein | Aufgabe | In unserer Animation |
|---|---|---|
| **Program Counter (PC)** | 4-Bit-Zähler, zeigt auf den nächsten Befehl | PC (cyan) |
| **Memory Address Register (MAR)** | Merkt sich die Adresse für den RAM | MAR (gelb, auf der ADDR-Leitung) |
| **RAM** | 16 × 8 Bit für Programm *und* Daten | RAM-Liste (gelb) |
| **Instruction Register (IR)** | Hält den aktuellen Befehl: obere 4 Bit Opcode, untere 4 Bit Operand | IR (blau) |
| **Controller/Sequencer** | Erzeugt aus Opcode und Takt-Schritt die Steuersignale | CONTROL UNIT (orange) |
| **Akkumulator (A)** | Hauptregister für Rechnungen | A (violett) |
| **B-Register** | Zweiter Operand für die ALU | B (violett) |
| **Adder/Subtracter (ALU)** | Rechnet A + B bzw. A − B | ALU (grün) |
| **Output-Register** | Zeigt das Ergebnis an (LEDs bzw. 7-Segment) | OUT (gelb) |

### Befehlsformat

```
  7 6 5 4   3 2 1 0
 [ Opcode ][ Operand ]
```

Vier Bit Opcode ergeben bis zu 16 Befehle, vier Bit Operand passen genau zu den
16 RAM-Adressen.

### Befehlssatz

Der Original-SAP-1 nach Malvino kennt nur fünf Befehle: `LDA`, `ADD`, `SUB`
(jeweils mit einer RAM-Adresse als Operand), `OUT` und `HLT`. Sprünge gibt es
erst ab SAP-2. Ben Eater ergänzt unter anderem `LDI` (Wert direkt laden), `STA`,
`JMP` und bedingte Sprünge.

Die Opcodes unserer Mini-CPU sind frei gewählt und stimmen **nicht** mit Malvinos
überein (Quelle Malvino: SFU-Notizen, siehe unten):

| Befehl | SAP-1 (Malvino) | Mini-CPU (`cpu.h`) |
|---|---|---|
| NOP | – | `0000` |
| LDA | `0000` (Adresse) | `0001` (Wert direkt, wie im Reel) |
| LDB | – | `0010` (Wert direkt) |
| ADD | `0001` (Adresse) | `0011` (A + B, ohne Operand) und `0111` (**mit Adresse**, wie Malvino) |
| SUB | `0010` (Adresse) | `1000` (Adresse, wie Malvino) |
| OUT | `1110` | `0100` |
| JMP | – | `0101` |
| STA | – (erst SAP-2 bzw. Ben Eater) | `0110` (A → RAM[Adresse]) |
| HLT | `1111` | – |

`ADD` mit Adresse heißt im Code `ADDM`, im Display aber wie bei Malvino einfach
`ADD 15`. Ob ein `ADD` den RAM liest, erkennt man am Operanden.

## Der Befehlszyklus (T-Zustände)

Ein Ringzähler teilt jeden Befehl in **T-Zustände** (Mikroschritte). Beim
SAP-1 sind es sechs: T1–T3 bilden den **Fetch-Zyklus**, der für jeden Befehl
gleich ist, T4–T6 den **Execute-Zyklus**, der vom Opcode abhängt. Nicht
benötigte Schritte bleiben leer (NOP). Nach T6 springt der Zähler auf T1 zurück.

| T | Name | Was passiert |
|---|---|---|
| T1 | Address State | PC → MAR (Adresse des nächsten Befehls) |
| T2 | Increment State | PC + 1 |
| T3 | Memory State | RAM[MAR] → IR (Befehl holen) |
| T4–T6 | Execute | je nach Opcode, z. B. bei `ADD`: Operand-Adresse → MAR, RAM → B, ALU → A |

Ben Eaters Variante kommt mit zwei Fetch-Schritten aus (PC → MAR, dann
RAM → IR und PC + 1 gleichzeitig) und hat bis zu fünf Mikroschritte pro Befehl.

## Unsere Mini-CPU im Vergleich

| | SAP-1 (Malvino) | Unsere Mini-CPU |
|---|---|---|
| Datenbreite | 8 Bit | 8 Bit |
| RAM | 16 Byte, Programm und Daten | 16 Byte, Programm und Daten (`program.h`), beschreibbar per `STA` |
| MAR | ja | ja, eigener Kasten auf der ADDR-Leitung |
| Befehle | LDA, ADD, SUB, OUT, HLT | NOP, LDA, LDB, ADD, ADD addr, SUB addr, STA, OUT, JMP |
| Operand bei LDA | RAM-Adresse | **Wert direkt** (wie Ben Eaters `LDI`) |
| Register B | wird per `ADD addr` / `SUB addr` aus dem RAM geladen | per `ADD addr` / `SUB addr` aus dem RAM **oder** per `LDB n` |
| Sprünge | keine | `JMP n` (wie Ben Eater) |
| Ablauf | 6 T-Zustände | Reel-Modus (Standard) oder SAP-1-Modus mit T1–T6 (siehe unten) |
| Überlauf | – | Phase OVERFLOW, danach Neustart (kein Carry-Flag) |

## Zwei Ablauf-Modi

Umschalten per Serial `M`, Standard in `config.h` (`DEFAULT_MODE`).

### Reel-Modus (Standard)

Die Phasen folgen dem Instagram-Vorbild und sind auf Anschaulichkeit ausgelegt.
Sie entsprechen den T-Zuständen nicht eins zu eins:

| Phase im Display | Text im Display | Entspricht beim SAP-1 | Anmerkung |
|---|---|---|---|
| **TICK** | `clock edge rises` | – | Macht die Taktflanke sichtbar, die jeden T-Zustand weiterschaltet |
| **PC** | `PC sends addr 03` | T1 Address State | PC → MAR über den ADDR-Bus |
| **FETCH** | `RAM -> IR: ADD 15` | T3 Memory State | RAM[MAR] → IR über den DATA-Bus |
| **DECODE** | `CU reads opcode` | – (läuft im Controller kombinatorisch mit) | Die CU zeigt die Operation, z. B. `A+=M[15]` |
| **EXECUTE** | `A = 1`, `OUT = A`, `IR -> MAR: 15`, `RAM[15] -> B`, `A = A + B`, `A = A - B`, `A -> RAM[15]`, `PC = 1` | T4–T6 | 1–3 Teilschritte, jeder mit eigenem Datenpaket; bei `ADD` und `SUB` laufen erst A und B in die ALU, dann das Ergebnis nach A; bei `JMP` läuft der IR-Operand in den PC |
| **PC + 1** | `next instruction` | T2 Increment State | Im Display erst am Ende, beim SAP-1 direkt nach T1 |
| **JUMP** | `next addr 01` | – | Ersetzt PC + 1: der PC steht schon auf dem Sprungziel (Schild „JUMP“) |

Ein einfacher Befehl hat sechs Phasen (3 s), `STA` hat sieben, `ADD addr` und `SUB addr` haben acht.

Die Kästchen **T1…T6** in der CLOCK-Zeile zeigen auch im Reel-Modus den T-Zustand aus
der Spalte „Entspricht beim SAP-1“. Bei `ADD 15` leuchten sie also in der Reihenfolge
– (TICK), T1, T3, – (DECODE), T4, T5, T6, T2. Die umgestellte Reihenfolge des Reels
wird damit direkt sichtbar. Bei `JMP` lädt EXECUTE (`PC = 1`) den PC (T4); die
anschließende Phase JUMP hat kein Kästchen.

In echter Hardware ist das Dekodieren kein eigener Schritt: Der Controller
übersetzt den Opcode laufend in Steuersignale. Die DECODE-Phase ist also eine
didaktische Zeitlupe.

### SAP-1-Modus

Die echte Reihenfolge nach Malvino, jeder Befehl hat genau sechs T-Zustände. In
der CLOCK-Zeile leuchtet das Kästchen des aktuellen T-Zustands (T1…T6).

| T | Phase im Display | Was passiert |
|---|---|---|
| T1 | **PC** | PC → MAR |
| T2 | **PC + 1** | PC zählt hoch |
| T3 | **FETCH** | RAM[MAR] → IR |
| T4–T6 | **EXECUTE** / **JUMP** | Teilschritte des Befehls; ungenutzte T-Zustände erscheinen grau als **IDLE** (`no operation`) |

Es gibt kein TICK und kein DECODE. Bei `JMP` lädt T4 den PC direkt, weil der PC
schon in T2 hochgezählt wurde.

Jede Phase bzw. jeder T-Zustand dauert einen Takt, standardmäßig 500 ms
(`PHASE_MS` in `config.h`).

## Die Beispielprogramme

Umschalten per Doppelklick auf BOOT oder Serial `1` – `4`.

### Programm 1 (Standard): Zweierpotenzen

```
0  LDA 1     ; A = 1
1  OUT       ; Ausgabe
2  STA 15    ; RAM[15] = A
3  ADD 15    ; B = RAM[15], A = A + B  -> A verdoppelt sich
4  JMP 1
F  0         ; Datenzelle
```

OUT zeigt 1, 2, 4, 8, … 128. Im Binärwert unter OUT wandert dabei eine einzelne 1
nach links. Das Programm nutzt alles, was den SAP-1 ausmacht: Der MAR adressiert
abwechselnd Befehle und die Datenzelle, `STA` schreibt in den RAM, `ADD 15` liest
von dort über den DATA-Bus nach B.

128 + 128 = 256 passt nicht mehr in 8 Bit: Die Phase heißt **OVERFLOW** (rot), der
Text lautet `256 > 255 -> A = 0`. Mit `RESTART_ON_OVERFLOW = true` (Standard in
`config.h`) startet die CPU danach neu: RAM neu geladen, Register gelöscht,
Adresse 0. Mit `false` wird OVERFLOW nur angezeigt; das Programm läuft mit
A = 0 weiter und bleibt bei 0 stehen (0 + 0 = 0). Ein Carry-Flag gibt es nicht.

### Programm 2: Countdown

```
0  ADD 14    ; A = 0 + 100
1  OUT       ; Ausgabe
2  SUB 15    ; A = A - 10
3  JMP 1
E  100       ; Datenzelle
F  10        ; Datenzelle
```

OUT zeigt 100, 90, 80, … 10, 0. Die 100 passt nicht in den 4-Bit-Operanden von `LDA`
(höchstens 15), deshalb kommt sie per `ADD` aus dem RAM. Nach der 0 ergibt `SUB` −10.
Ohne Vorzeichen gibt es in 8 Bit keine negativen Zahlen, also OVERFLOW
(`-10 < 0 -> A = 246`) und Neustart. Eine Runde dauert knapp 2 Minuten.

### Programm 3: Zickzack +4/−2

```
0  ADD 14    ; A = A + 4
1  OUT       ; Ausgabe
2  SUB 15    ; A = A - 2
3  OUT       ; Ausgabe
4  JMP 0
E  4         ; Datenzelle
F  2         ; Datenzelle
```

OUT zeigt 4, 2, 6, 4, 8, 6, … Nach dem Laden ist A = 0, deshalb braucht es kein `LDA`.
`SUB` läuft wie `ADD` mit Adresse ab (IR → MAR, RAM → B, ALU → A), nur rechnet die ALU
A − B und zeigt „−“ statt „+“. Pro Runde steigt der Wert um 2, der Überlauf
(`256 > 255 -> A = 0`) kommt erst nach gut einer halben Stunde. Ein Ergebnis unter 0
meldet die CPU ebenfalls als OVERFLOW (siehe Programm 2).

### Programm 4: das Programm aus dem Reel

```
0  LDA 5    ; A = 5
1  LDB 3    ; B = 3
2  ADD      ; A = A + B
3  OUT      ; Ausgabe = A
4  JMP 2    ; zurück zu Adresse 2
```

Nach dem Start steht 5 in A und 3 in B. Danach läuft die Schleife
`ADD → OUT → JMP` endlos, und die Ausgabe zählt 8, 11, 14, … in 3er-Schritten
bis 254. Der nächste `ADD` ergibt 257 → OVERFLOW (`257 > 255 -> A = 1`), dann
Neustart.

## Quellen und weiterführende Links

**Grundlagen**
- [Simple-As-Possible computer – Wikipedia](https://en.wikipedia.org/wiki/Simple-As-Possible_computer)
- Malvino, Albert Paul; Brown, Jerald A.: *Digital Computer Electronics*,
  3. Auflage, McGraw-Hill 1993, S. 140–212, ISBN 0-02-800594-5
- [SAP-1 Instructions and Instruction Cycle](https://deeprajbhujel.blogspot.com/2015/12/sap-1-instructions-and-instruction-cycle.html) –
  T-Zustände, Ringzähler, Fetch/Execute
- [Some Notes on the SAP-1 (Simon Fraser University, PDF)](https://www2.cs.sfu.ca/CourseCentral/150/dbg/overheads/w7_sap-1-notes.pdf) –
  Befehlsformat, Opcodes, Fetch- und Execute-Taktzyklen, Steuersignale

**Ben Eater**
- [Building an 8-bit breadboard computer (eater.net)](https://eater.net/8bit) – Videos und Schaltpläne
- [CPU control logic](https://eater.net/8bit/control) – Mikrocode und Steuersignale

**Nachbauten**
- [dangrie158/SAP-1](https://dangrie158.github.io/SAP-1/isa.html) – Befehlssatz mit Mikroschritten
- [waldeir/SAP-1](https://github.com/waldeir/SAP-1) – SAP-1 in VHDL
- [TomNisbet/nqsap](https://github.com/TomNisbet/nqsap) – erweiterter „Not Quite“ SAP mit 6502-ähnlichem Befehlssatz

**Vorbild der Animation**
- [Instagram-Reel von robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/) (Referenzbilder in `docs/reference/`)
