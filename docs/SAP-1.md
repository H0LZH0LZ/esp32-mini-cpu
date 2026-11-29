# Hintergrund: Der SAP-1 und unsere Mini-CPU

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
| **Memory Address Register (MAR)** | Merkt sich die Adresse für den RAM | ADDR-Leitung |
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
| LDA | `0000` (Adresse) | `0001` (Wert direkt) |
| LDB | – | `0010` (Wert direkt) |
| ADD | `0001` (Adresse) | `0011` (A + B, ohne Operand) |
| SUB | `0010` (Adresse) | – |
| OUT | `1110` | `0100` |
| JMP | – | `0101` |
| HLT | `1111` | – |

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
| RAM | 16 Byte | bis 16 Befehle (`program.h`) |
| Befehle | LDA, ADD, SUB, OUT, HLT | NOP, LDA, LDB, ADD, OUT, JMP |
| Operand bei LDA | RAM-Adresse | **Wert direkt** (wie Ben Eaters `LDI`) |
| Register B | wird per `ADD addr` aus dem RAM geladen | eigener Befehl `LDB n` |
| Sprünge | keine | `JMP n` (wie Ben Eater) |
| Schritte pro Befehl | 6 T-Zustände | 6 Phasen (siehe unten) |

Die direkten Werte und `LDB` halten das Programm kurz: Es braucht keine
Datenzellen im RAM, und jede Zeile im Display ist ein Befehl.

### Phasen auf dem Display vs. T-Zustände

Die sechs Phasen der Animation folgen dem Instagram-Vorbild und sind auf
Anschaulichkeit ausgelegt. Sie entsprechen den T-Zuständen nicht eins zu eins:

| Phase im Display | Text im Display | Entspricht beim SAP-1 | Anmerkung |
|---|---|---|---|
| **TICK** | `clock edge rises` | – | Macht die Taktflanke sichtbar, die jeden T-Zustand weiterschaltet |
| **PC** | `PC sends addr 03` | T1 Address State | PC → MAR über den ADDR-Bus |
| **FETCH** | `RAM -> IR: ADD` | T3 Memory State | RAM → IR über den DATA-Bus |
| **DECODE** | `CU reads opcode` | – (läuft im Controller kombinatorisch mit) | Die CU zeigt die Operation, z. B. `A = A + B` |
| **EXECUTE** | `A = 5`, `A = A + B`, `OUT = A`, `PC = 2` | T4–T6 | Die eigentliche Ausführung; bei `JMP` entscheidet hier nur die CU |
| **PC + 1** | `next instruction` | T2 Increment State | Im Display erst am Ende, beim SAP-1 direkt nach T1 |
| **JUMP** | `next addr 02` | Execute von `JMP` | Ersetzt PC + 1: IR-Operand → PC |

Jede Phase dauert einen Takt. Ein Befehl hat immer sechs Phasen und dauert
standardmäßig 3 s, also 500 ms pro Phase (`INSTRUCTION_MS` in `config.h`).

In echter Hardware ist das Dekodieren kein eigener Schritt: Der Controller
übersetzt den Opcode laufend in Steuersignale. Die DECODE-Phase ist also eine
didaktische Zeitlupe.

## Das Beispielprogramm

```
0  LDA 5    ; A = 5
1  LDB 3    ; B = 3
2  ADD      ; A = A + B
3  OUT      ; Ausgabe = A
4  JMP 2    ; zurück zu Adresse 2
```

Nach dem Start steht 5 in A und 3 in B. Danach läuft die Schleife
`ADD → OUT → JMP` endlos, und die Ausgabe zählt 8, 11, 14, … in
3er-Schritten bis 254.

Der nächste `ADD` ergibt 257 und passt nicht mehr in 8 Bit. Die Phase heißt
dann **OVERFLOW** (rot), der Text lautet `257 > 255 -> A = 1`, und A bricht
auf 1 um. Mit `RESTART_ON_OVERFLOW = true` (Standard in `config.h`) startet die
CPU danach neu bei Adresse 0 mit gelöschten Registern. OUT zeigt die 1 also nie
an. Mit `false` wird OVERFLOW nur angezeigt, danach geht das Programm normal weiter
und OUT zählt 1, 4, 7, … Ein Carry-Flag wie bei Ben Eater gibt es nicht.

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

**Nachbauten und Simulatoren**
- [dangrie158/SAP-1](https://dangrie158.github.io/SAP-1/isa.html) – Befehlssatz mit Mikroschritten
- [SAP-1 Online-Simulator (aserrano.es)](https://aserrano.es/portafolio/informatica-con-processing/sap1english/) –
  Malvinos SAP-1 im Browser (LDA, ADD, SUB, OUT, HLT), auch auf
  [Spanisch](https://aserrano.es/portafolio/informatica-con-processing/sap1/)
- [waldeir/SAP-1](https://github.com/waldeir/SAP-1) – SAP-1 in VHDL
- [TomNisbet/nqsap](https://github.com/TomNisbet/nqsap) – erweiterter „Not Quite“ SAP mit 6502-ähnlichem Befehlssatz

**Vorbild der Animation**
- [Instagram-Reel von robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/) (Referenzbilder in `docs/reference/`)
