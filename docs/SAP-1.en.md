# Background: the SAP-1 and our mini CPU

🇩🇪 [Deutsch](SAP-1.md) · 🇬🇧 **English**

The animation on the display is modeled on the **SAP-1**, the “Simple-As-Possible”
computer. This document explains where it comes from, how it works and where our
mini CPU deliberately differs.

## Origin

The SAP comes from the textbook *Digital Computer Electronics* by
Albert Paul Malvino and Jerald A. Brown (3rd edition 1993, McGraw-Hill;
the first edition appeared as early as 1977). It serves there as a teaching example
of how to build and analyze complex digital systems. The book develops three
generations one after another:

| Version | In short |
|---|---|
| **SAP-1** | Minimal computer: 16 bytes of RAM, few instructions, no jumps |
| **SAP-2** | More instructions, jumps, input/output – Turing complete |
| **SAP-3** | Instruction set modeled on and upward compatible with the Intel 8080/8085 |

All SAP instructions are a subset of the 8080/8085 instruction set.

The SAP-1 became widely known through **Ben Eater**, who builds and explains an 8-bit
SAP computer from 74xx logic chips on breadboards, step by step, on YouTube. His design
adds jumps and more instructions and is therefore Turing complete. Countless
recreations in hardware, FPGA/Verilog/VHDL and software are based on it.

## SAP-1 architecture

The SAP-1 is a **bus-oriented** computer: all components hang on one shared 8-bit
bus. A component may only drive the bus when the controller allows it (tri-state
drivers).

| Component | Job | In our animation |
|---|---|---|
| **Program Counter (PC)** | 4-bit counter, points to the next instruction | PC (cyan) |
| **Memory Address Register (MAR)** | Holds the address for the RAM | MAR (yellow, on the ADDR line) |
| **RAM** | 16 × 8 bits for program *and* data | RAM list (yellow) |
| **Instruction Register (IR)** | Holds the current instruction: upper 4 bits opcode, lower 4 bits operand | IR (blue) |
| **Controller/Sequencer** | Generates the control signals from opcode and clock step | CONTROL UNIT (orange) |
| **Accumulator (A)** | Main register for arithmetic | A (violet) |
| **B register** | Second operand for the ALU | B (violet) |
| **Adder/Subtracter (ALU)** | Computes A + B or A − B | ALU (green) |
| **Output register** | Shows the result (LEDs or 7-segment) | OUT (yellow) |

### Instruction format

```
  7 6 5 4   3 2 1 0
 [ Opcode ][ Operand ]
```

Four opcode bits allow up to 16 instructions, four operand bits match exactly the
16 RAM addresses.

### Instruction set

The original SAP-1 by Malvino knows only five instructions: `LDA`, `ADD`, `SUB`
(each with a RAM address as operand), `OUT` and `HLT`. Jumps only arrive with the
SAP-2. Ben Eater adds `LDI` (load immediate), `STA`, `JMP` and conditional jumps,
among others.

The opcodes of our mini CPU were chosen freely and do **not** match Malvino’s
(source for Malvino: SFU notes, see below):

| Instruction | SAP-1 (Malvino) | Mini CPU (`cpu.h`) |
|---|---|---|
| NOP | – | `0000` |
| LDA | `0000` (address) | `0001` (immediate value, as in the reel) |
| LDB | – | `0010` (immediate value) |
| ADD | `0001` (address) | `0011` (A + B, no operand) and `0111` (**with address**, as in Malvino) |
| SUB | `0010` (address) | `1000` (address, as in Malvino) |
| OUT | `1110` | `0100` |
| JMP | – | `0101` |
| STA | – (only SAP-2 / Ben Eater) | `0110` (A → RAM[address]) |
| HLT | `1111` | – |

`ADD` with an address is called `ADDM` in the code, but on the display it is simply
`ADD 15`, as in Malvino. The operand tells you whether an `ADD` reads the RAM.

## The instruction cycle (T-states)

A ring counter divides every instruction into **T-states** (micro-steps). The SAP-1
has six: T1–T3 form the **fetch cycle**, which is the same for every instruction,
T4–T6 the **execute cycle**, which depends on the opcode. Unused steps stay empty
(NOP). After T6 the counter wraps back to T1.

| T | Name | What happens |
|---|---|---|
| T1 | Address state | PC → MAR (address of the next instruction) |
| T2 | Increment state | PC + 1 |
| T3 | Memory state | RAM[MAR] → IR (fetch the instruction) |
| T4–T6 | Execute | depends on the opcode, e.g. for `ADD`: operand address → MAR, RAM → B, ALU → A |

Ben Eater’s variant manages with two fetch steps (PC → MAR, then RAM → IR and PC + 1
at the same time) and has up to five micro-steps per instruction.

## Our mini CPU compared

| | SAP-1 (Malvino) | Our mini CPU |
|---|---|---|
| Data width | 8 bits | 8 bits |
| RAM | 16 bytes, program and data | 16 bytes, program and data (`program.h`), writable via `STA` |
| MAR | yes | yes, own box on the ADDR line |
| Instructions | LDA, ADD, SUB, OUT, HLT | NOP, LDA, LDB, ADD, ADD addr, SUB addr, STA, OUT, JMP |
| Operand of LDA | RAM address | **immediate value** (like Ben Eater’s `LDI`) |
| B register | loaded from RAM by `ADD addr` / `SUB addr` | from RAM by `ADD addr` / `SUB addr` **or** via `LDB n` |
| Jumps | none | `JMP n` (like Ben Eater) |
| Sequence | 6 T-states | reel mode (default) or SAP-1 mode with T1–T6 (see below) |
| Overflow | – | phase OVERFLOW, then restart (no carry flag) |

## Two sequence modes

Switch via serial `M`, default in `config.h` (`DEFAULT_MODE`).

### Reel mode (default)

The phases follow the Instagram original and are designed to be easy to follow.
They do not map one-to-one to the T-states:

| Phase on display | Text on display | Corresponds on the SAP-1 to | Note |
|---|---|---|---|
| **TICK** | `clock edge rises` | – | Makes visible the clock edge that advances every T-state |
| **PC** | `PC sends addr 03` | T1 address state | PC → MAR via the ADDR bus |
| **FETCH** | `RAM -> IR: ADD 15` | T3 memory state | RAM[MAR] → IR via the DATA bus |
| **DECODE** | `CU reads opcode` | – (happens combinationally in the controller) | The CU shows the operation, e.g. `A+=M[15]` |
| **EXECUTE** | `A = 1`, `OUT = A`, `IR -> MAR: 15`, `RAM[15] -> B`, `A = A + B`, `A = A - B`, `A -> RAM[15]`, `PC = 1` | T4–T6 | 1–3 sub-steps, each with its own data packet; for `ADD` and `SUB` A and B first travel into the ALU, then the result to A; for `JMP` the IR operand travels into the PC |
| **PC + 1** | `next instruction` | T2 increment state | On the display only at the end, on the SAP-1 right after T1 |
| **JUMP** | `next addr 01` | – | Replaces PC + 1: the PC already holds the jump target (“JUMP” tag) |

A simple instruction has six phases (3 s), `STA` has seven, `ADD addr` and `SUB addr` have eight.

The boxes **T1…T6** in the CLOCK row also show, in reel mode, the T-state from the
column “Corresponds on the SAP-1 to”. For `ADD 15` they light up in the order
– (TICK), T1, T3, – (DECODE), T4, T5, T6, T2. This makes the reel’s reordering
directly visible. For `JMP`, EXECUTE (`PC = 1`) loads the PC (T4); the following
JUMP phase has no box.

In real hardware decoding is not a separate step: the controller translates the
opcode into control signals continuously. The DECODE phase is therefore a didactic
slow motion.

### SAP-1 mode

The real order according to Malvino; every instruction has exactly six T-states. The
box of the current T-state (T1…T6) lights up in the CLOCK row.

| T | Phase on display | What happens |
|---|---|---|
| T1 | **PC** | PC → MAR |
| T2 | **PC + 1** | PC counts up |
| T3 | **FETCH** | RAM[MAR] → IR |
| T4–T6 | **EXECUTE** / **JUMP** | Sub-steps of the instruction; unused T-states appear gray as **IDLE** (`no operation`) |

There is no TICK and no DECODE. For `JMP`, T4 loads the PC directly, because the PC
was already incremented in T2.

Every phase or T-state takes one clock cycle, 500 ms by default
(`PHASE_MS` in `config.h`).

## The example programs

Switch with a double click on BOOT or serial `1` – `4`.

### Program 1 (default): powers of two

```
0  LDA 1     ; A = 1
1  OUT       ; output
2  STA 15    ; RAM[15] = A
3  ADD 15    ; B = RAM[15], A = A + B  -> A doubles
4  JMP 1
F  0         ; data cell
```

OUT shows 1, 2, 4, 8, … 128. In the binary value below OUT a single 1 moves to the
left. The program uses everything that makes the SAP-1 what it is: the MAR alternately
addresses instructions and the data cell, `STA` writes to the RAM, `ADD 15` reads it
back via the DATA bus into B.

128 + 128 = 256 no longer fits into 8 bits: the phase is called **OVERFLOW** (red), the
text reads `256 > 255 -> A = 0`. With `RESTART_ON_OVERFLOW = true` (default in
`config.h`) the CPU then restarts: RAM reloaded, registers cleared, address 0. With
`false` OVERFLOW is only shown; the program continues with A = 0 and stays at 0
(0 + 0 = 0). There is no carry flag.

### Program 2: countdown

```
0  ADD 14    ; A = 0 + 100
1  OUT       ; output
2  SUB 15    ; A = A - 10
3  JMP 1
E  100       ; data cell
F  10        ; data cell
```

OUT shows 100, 90, 80, … 10, 0. The 100 does not fit into the 4-bit operand of `LDA`
(15 at most), so it comes from RAM via `ADD`. After 0, `SUB` yields −10. Unsigned 8-bit
values cannot be negative, hence OVERFLOW (`-10 < 0 -> A = 246`) and a restart. One
round takes just under 2 minutes.

### Program 3: zigzag +4/−2

```
0  ADD 14    ; A = A + 4
1  OUT       ; output
2  SUB 15    ; A = A - 2
3  OUT       ; output
4  JMP 0
E  4         ; data cell
F  2         ; data cell
```

OUT shows 4, 2, 6, 4, 8, 6, … After loading, A is 0, so no `LDA` is needed. `SUB` runs
like `ADD` with an address (IR → MAR, RAM → B, ALU → A), except that the ALU computes
A − B and shows “−” instead of “+”. The value rises by 2 per round, so the overflow
(`256 > 255 -> A = 0`) only comes after a good half hour. A result below 0 is also
reported as OVERFLOW (see program 2).

### Program 4: the program from the reel

```
0  LDA 5    ; A = 5
1  LDB 3    ; B = 3
2  ADD      ; A = A + B
3  OUT      ; output = A
4  JMP 2    ; back to address 2
```

After the start, A holds 5 and B holds 3. Then the loop `ADD → OUT → JMP` runs
forever and the output counts 8, 11, 14, … in steps of 3 up to 254. The next `ADD`
gives 257 → OVERFLOW (`257 > 255 -> A = 1`), then restart.

## Sources and further reading

**Fundamentals**
- [Simple-As-Possible computer – Wikipedia](https://en.wikipedia.org/wiki/Simple-As-Possible_computer)
- Malvino, Albert Paul; Brown, Jerald A.: *Digital Computer Electronics*,
  3rd edition, McGraw-Hill 1993, pp. 140–212, ISBN 0-02-800594-5
- [SAP-1 Instructions and Instruction Cycle](https://deeprajbhujel.blogspot.com/2015/12/sap-1-instructions-and-instruction-cycle.html) –
  T-states, ring counter, fetch/execute
- [Some Notes on the SAP-1 (Simon Fraser University, PDF)](https://www2.cs.sfu.ca/CourseCentral/150/dbg/overheads/w7_sap-1-notes.pdf) –
  instruction format, opcodes, fetch and execute clock cycles, control signals

**Ben Eater**
- [Building an 8-bit breadboard computer (eater.net)](https://eater.net/8bit) – videos and schematics
- [CPU control logic](https://eater.net/8bit/control) – microcode and control signals

**Recreations**
- [dangrie158/SAP-1](https://dangrie158.github.io/SAP-1/isa.html) – instruction set with micro-steps
- [waldeir/SAP-1](https://github.com/waldeir/SAP-1) – SAP-1 in VHDL
- [TomNisbet/nqsap](https://github.com/TomNisbet/nqsap) – extended “Not Quite” SAP with a 6502-like instruction set

**Inspiration for the animation**
- [Instagram reel by robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/) (reference frames in `docs/reference/`)
