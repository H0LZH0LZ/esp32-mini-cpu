# esp32-mini-cpu

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

An animated mini CPU on a 1.47" display: watch a SAP-1-style processor run a small
program live – clock, program counter, RAM, registers, ALU and output, step by step
(TICK → PC → FETCH → DECODE → EXECUTE → PC + 1).

> Recreation of this [Instagram reel by robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/),
> adapted to a 1.47" display in landscape orientation.

![Animation: the mini CPU computing powers of two (from the emulation, real time)](docs/mini_cpu.gif)

### Links & documents
- **[Project page](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=en)** – overview and complete
  documentation in the browser, with the running CPU to try out
- **[Try it without a board](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=en)** – the firmware runs as
  an emulation on the project page (WebAssembly, the same code as on the board): pause,
  single step, next step, slow motion, program choice and fullscreen by clicking the display
- **[Install the firmware](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=en#kap2)** – write it to the
  board right from the browser (Chrome/Edge on a PC), no Arduino software needed · detects
  ESP32-S3 and ESP32-C6 automatically
- **[Building blocks](#the-building-blocks-of-the-cpu)** and **[Instructions](#the-instructions)** –
  what PC, MAR, IR, CU, ALU … do and which instructions can be in RAM
- **[SAP-1 background](docs/SAP-1.en.md)** – T-states and differences from the original

<!-- TODO: add a photo of the real board once the replacement display has arrived -->
*Photo of the board coming soon.* More screenshots: [EXECUTE](docs/screenshot_execute.png),
[SAP-1 mode with T1–T6](docs/screenshot_sap1.png).

## Hardware
One of these boards – no wiring needed. When compiling, the firmware detects the selected
Arduino board and picks the right pins on its own (`board.h`).

| Board | Chip | Connector |
|---|---|---|
| [Waveshare ESP32-S3-LCD-1.47](https://www.waveshare.com/wiki/ESP32-S3-LCD-1.47) | ESP32-S3R8, 16 MB flash, 8 MB PSRAM | USB-A stick |
| [Waveshare ESP32-C6-LCD-1.47](https://www.waveshare.com/wiki/ESP32-C6-LCD-1.47) | ESP32-C6, 4 MB flash | USB-C |
| [LILYGO T-Display-S3](https://github.com/Xinyuan-LilyGO/T-Display-S3) | ESP32-S3R8, 16 MB flash, 8 MB PSRAM | USB-C |

Waveshare: 1.47" display (ST7789, 172×320), RGB LED, microSD, BOOT button.
LILYGO T-Display-S3: 1.9" display (ST7789, 170×320, 8-bit parallel bus), two buttons, no RGB LED –
the picture is the same, minus one empty pixel row at the top and bottom. **Not yet tested on the device.**

## Software
- Arduino IDE or arduino-cli
- Board package “esp32 by Espressif Systems” ≥ 3.0 (tested with 3.3.1)
- Library [LovyanGFX](https://github.com/lovyan03/LovyanGFX) ≥ 1.3 (older versions do not
  compile for the ESP32-S3 with core 3.3)

## Contents
| Folder | Purpose |
|---|---|
| `display_test/` | Hardware check: colors, orientation, edge offset, LED |
| `mini_cpu/` | The CPU animation |
| `tools/flash.ps1` | Compile + flash, detects port and chip automatically |
| `tools/screenshot.ps1` | Grabs the current frame from the board via USB as PNG |
| `tools/emu_gif.py` | Creates the preview GIF from the browser emulation, no board needed |
| `tools/make_gif.ps1` | Turns screenshots from the board into an animated GIF |
| `web/`, `tools/build_web.sh` | Web flasher page; GitHub Actions builds and publishes it on every push |
| `emu/` | Browser emulation: compiles the firmware code to WebAssembly (replicates the LovyanGFX/Arduino functions used) |
| `tools/ewt-de/` | Builds ESP Web Tools with German texts into `web/ewt/` |
| `tools/compare.ps1` | Puts a frame of the original reel next to a screenshot |

## Quick start
**With PowerShell (recommended):** plug in the board, then in the repo folder run
```
.\tools\flash.ps1
```
The script finds the port, detects ESP32-S3 or ESP32-C6 via esptool and builds with the
matching settings. The LILYGO T-Display-S3 has the same chip as the Waveshare S3, so use
`.\tools\flash.ps1 -Chip tdisplays3` for it. If Windows reports that running scripts is disabled:
```
powershell -ExecutionPolicy Bypass -File .\tools\flash.ps1
```

**With the Arduino IDE:**
| Setting | ESP32-S3-LCD-1.47 | ESP32-C6-LCD-1.47 | LILYGO T-Display-S3 |
|---|---|---|---|
| Board | ESP32S3 Dev Module | ESP32C6 Dev Module | LilyGo T-Display-S3 |
| USB CDC On Boot | Enabled | Enabled | Enabled |
| Flash Size | 16MB | (default) | (default) |
| PSRAM | OPI PSRAM | – | (default) |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) | (default) | 16M Flash (3MB APP/9.9MB FATFS) |

Then open `mini_cpu/mini_cpu.ino` and upload. If the S3 refuses to flash: hold BOOT,
plug in the stick, release BOOT.

## Controls
| Action | BOOT button | Serial (115200 baud) |
|---|---|---|
| Pause / resume | short press | `P` |
| Switch program | double click | `1` – `4` |
| Single-step mode on/off | long press (0.7–2 s, takes effect on release) | `T` |
| Next step (in single-step mode) | short press | `N` |
| Sequence reel ↔ SAP-1 (T1–T6) | – | `M` |
| Restart CPU | – | `R` |
| Screenshot | – | `S` (see `tools/screenshot.ps1`) |
| Slow motion (4× slower) on/off | very long press (from 2 s) | `Z` |

In **reel mode** (default) every instruction runs like in the original:
TICK → PC → FETCH → DECODE → EXECUTE → PC + 1 (or JUMP). Instructions with a RAM address
have several EXECUTE sub-steps. **SAP-1 mode** shows the real order with six T-states
(T1 PC → MAR, T2 PC + 1, T3 RAM → IR, T4–T6 execute).

When you switch programs, the start screen shows the number and name of the program. After that,
the number (P1–P4) stays at the bottom right, in the color of the current phase.

In both modes the CLOCK row shows the boxes **T1…T6**. In reel mode the box of the T-state
that the phase corresponds to on a real SAP-1 lights up (PC = T1, FETCH = T3,
EXECUTE = T4–T6, PC + 1 = T2), so you can see how the reel reorders the steps.
TICK and DECODE light no box, because the SAP-1 has no such steps.

At power-up and on every program change the display shows the start screen
“ESP32 MINI CPU” with a progress bar for two seconds. On a phase change the phase word at the bottom left cross-fades in place
(the old one fades out, the new one brightens).

The RGB LED flashes in the color of the phase on every clock tick: once and dimmed in
automatic mode, as a double beat (“lub-dub”) in single-step mode and slow motion. The serial console
prints every phase, e.g.
`[T1 PC      ] PC sends addr 03     | PC=03 MAR=03 A=4 B=2 OUT=4 IR=6F`.

## Customizing
- **Programs:** `mini_cpu/program.h` – instructions `LDA n`, `LDB n` (immediate value), `ADD`
  (A + B), `ADD addr` (B = RAM[addr], A = A + B), `SUB addr` (A = A − B), `STA addr`, `OUT`, `JMP n`, `NOP`;
  data cells with `DAT(address, value)`
- **Speed:** `PHASE_MS` in `mini_cpu/config.h` (default 0.5 s per phase)
- **Start:** `DEFAULT_PROGRAM` and `DEFAULT_MODE` in `mini_cpu/config.h`
- **Overflow:** `RESTART_ON_OVERFLOW` in `mini_cpu/config.h`

Code comments and serial help texts are in German.

## The building blocks of the CPU
The mini CPU is a complete little 8-bit computer. Every box on the display is a building block
with a fixed job and a fixed color. When it lights up, it is at work.

| Short | Name | Job |
|---|---|---|
| CPU | Central Processing Unit, processor | Everything inside the white frame with the pins: control unit, registers and arithmetic unit together |
| CLOCK | Clock | The heartbeat: with every clock edge the CPU moves one step on. The wave at the top shows the last ticks, T1–T6 the current step of the instruction |
| PC | Program Counter | Remembers the address of the next instruction in RAM and then counts up by one (0–15). A jump (`JMP`) sets it to a new value |
| MAR | Memory Address Register | Holds the address at which RAM is being read or written |
| RAM | Random Access Memory | 16 cells of 8 bits for program and data; only the used cells are shown |
| IR | Instruction Register | Holds the instruction being executed: as text at the top, as a bit pattern below |
| CU | Control Unit | Reads the opcode in the IR and switches on the right building blocks step by step |
| A | Register A | Stores a value (8 bits) for the calculation in the ALU; loaded with `LDA` |
| B | Register B | Stores a value (8 bits) for the calculation in the ALU; loaded with `LDB`, or from RAM by `ADD addr` / `SUB addr` |
| ALU | Arithmetic Logic Unit | Calculates with A and B; the mini CPU can add and subtract (shown as + or −), the result goes back into A |
| OUT | Output register | Shows a value to the outside world, as a number and as a bit pattern |
| ADDR / DATA | Address bus / data bus | Lines between CPU and RAM: the address on ADDR, the content on DATA |

The colored boxes travelling along the lines are data packets: they show which value is being
copied from where to where.

## The instructions
A program is a sequence of instructions in RAM, starting at address 0. Every instruction is one byte:
```
0001 0101     = LDA 5
│    └─ operand: with what? (number or address 0–15) → 5
└────── opcode:  what?                               → LDA
```

| Instruction | Opcode | Effect |
|---|---|---|
| `NOP` | 0000 | Do nothing |
| `LDA n` | 0001 | A = n (load the number 0–15 directly) |
| `LDB n` | 0010 | B = n |
| `ADD` | 0011 | A = A + B |
| `OUT` | 0100 | OUT = A (show the value) |
| `JMP n` | 0101 | PC = n – continue at address n next |
| `STA addr` | 0110 | RAM[addr] = A (store A in memory) |
| `ADD addr` | 0111 | B = RAM[addr], then A = A + B |
| `SUB addr` | 1000 | B = RAM[addr], then A = A − B |

Besides instructions, RAM can also hold plain **data**, shown in light blue as `F =  16`
(address F, value 16). `STA` writes such cells, `ADD addr` and `SUB addr` read them.

**How every instruction runs:** the PC sends its address to the MAR (PC), RAM delivers the
instruction to the IR (FETCH), the CU reads the opcode (DECODE) and executes it in one to three
steps (EXECUTE). Then the PC points to the next instruction (PC + 1) or to the jump target (JUMP).
All values have 8 bits (0–255); if a result gets larger or drops below 0, the display shows OVERFLOW and restarts.
How this differs from the real SAP-1: [docs/SAP-1.en.md](docs/SAP-1.en.md).

## Step by step

A processor does not run a program all at once but in many small steps that always repeat. Here you follow the program “powers of two” instruction by instruction: how the CPU fetches, decodes and executes an instruction. The program sits in memory on the left (`LDA 1`, `OUT`, `STA 15`, `ADD 15`, `JMP 1`). It calculates 1, 2, 4, 8 … and shows every number in the output on the right.
**Every instruction runs through the same round: clock, address, fetch, decode, execute, count on. Only the execute part depends on the instruction.**

*Try it:* on the [web page](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=en#kap6) the play button ▶ (“Try it”) jumps to exactly this point in the running emulation. On the board via serial: `1` loads the program, `T` turns on single step, `N` moves one step on.

### 01 Clock

The CPU does nothing on its own. Only a rising clock edge (**TICK**) starts the next step. The clock wave (CLOCK) rolls along the top, and a small white arrow marks the current edge.

To its left, **T1–T6** show the timing steps of an instruction (T-states): which clock step of the instruction the CPU is in. During TICK the display stays empty. Press “Next step”: every press is exactly one step.

Why a clock at all? Many building blocks in the CPU work at the same time, and their signals take different amounts of time to travel along the lines. The clock makes them all switch at the same moment: only once the signals are stable does every register take its new value on the next edge. That way nothing gets mixed up.

> **Key point:** Normally one step takes 500 ms, so one instruction takes about 3 seconds – four times as long in slow motion. A real processor manages billions of ticks per second – the sequence is the same.

### 02 Fetch

The **program counter** (PC, cyan) holds 00: the next instruction sits in **memory** (RAM) at address 0. The PC sends this address over the **address bus** (ADDR) into the **memory address register** (MAR). As soon as it arrives, RAM marks cell 0.

Next step – **FETCH**: the content of the cell, `LDA 1`, travels over the **data bus** (DATA) into the **instruction register** (IR). There it also appears as the bit pattern `0001 0001`.

Watch the colors: the line something is currently travelling along lights up in the color of the phase. The small box on it is the data packet carrying the value. Building blocks with nothing to do are dimmed. During fetch the instruction register stays empty until the packet arrives.

> **Key point:** Memory does not tell instructions and numbers apart. Whatever lands in the instruction register is read as an instruction.

### 03 Decode

**DECODE**: the **control unit** (CU, orange) reads the upper four bits in the instruction register (IR), the **opcode** (operation code) `0001`. From it, it knows: `LDA` (load A), “load a number into register A”.

The lower four bits, the **operand** `0001`, say with what: with the number 1. The control unit shows the operation `A = 1`.

With 4 bits for the opcode, the mini CPU knows up to 16 instructions; nine of them are used (chapter 5). The other 4 bits cover numbers and addresses from 0 to 15 – which is why memory has exactly 16 cells.

> **Key point:** The control unit does not calculate anything itself. It only decides which building blocks work together in the next steps.

### 04 Execute

**EXECUTE**: the operand 1 goes from the instruction register (IR) over the internal bus into **register A** (the accumulator, which holds values for calculating). A now shows 1.

Next step – **PC + 1**: the program counter (PC) moves from 00 to 01. The first instruction is complete, and the round starts again with `OUT` (output).

`LDA` needs just one execute step (T4). Other instructions need two or three, as `STA` and `ADD` will show. The next instruction, `OUT`, copies A into the **output register** (OUT): the large digit on the right then shows 1, with the bit pattern `0000 0001` below it.

> **Key point:** Here the program counter counts up at the very end, as in the Instagram original. In the real SAP-1 (on the board: serial `M`) this already happens in T2, right after the address.

### 05 Store

The third instruction, `STA 15` (store A at address 15), needs two execute steps. First the address 15 goes from the instruction register (IR) into the **memory address register** (MAR) – up along the inner edge of the chip.

Next step: the value from register A travels into memory (RAM), into cell F (hexadecimal for 15). Afterwards the light-blue data cell shows `F = 1`.

Until now, memory only held the program. With `STA` the CPU stores a value of its own there, which it can read back later. Registers are fast, but there are only a few; memory has many cells. Real programs therefore constantly move values back and forth between the two.

> **Key point:** An address instruction uses the memory address register twice: first to fetch the instruction, then for the data.

### 06 Calculate

`ADD 15` (add the value at address 15) first fetches the value from cell F: address into the memory address register (MAR), then `RAM[15] → B`, from memory into register B. Now A and B both hold 1.

In the third execute step (T6), A and B send their values into the **arithmetic logic unit** (ALU). It shows “+”, and the result 2 goes back to A in green.

The arithmetic logic unit has no memory of its own: it always calculates with whatever is in A and B at that moment, and the result goes back into A. That is why A is also called the accumulator – the result accumulates there round after round.

> **Key point:** The trick of the program: A is stored in F and then added to itself. So A doubles every round: 1, 2, 4, 8 …

### 07 Jump

`JMP 1` (jump to address 1) writes the operand 1 straight into the **program counter** (PC) (cyan packet). Instead of PC + 1 comes **JUMP**, with a sign above the PC.

Next step: the clock now fetches `OUT` from cell 1 again instead of an instruction from cell 5. The program runs as a loop.

Without a jump, the program counter would simply keep counting and continue at address 5, where there is no instruction any more (an empty cell counts as `NOP`, “do nothing”). `JMP 1` creates a loop of `OUT`, `STA`, `ADD` and `JMP`: every round doubles A and outputs the result – 1, 2, 4, 8 … up to 128.

> **Key point:** A jump is nothing more than a new value in the program counter. That is all a loop needs.

### Common question: why does the output (OUT) show 1 again after 128?

An 8-bit register can hold 2⁸ = 256 different values, i.e. 0 to 255. 128 + 128 = 256 no longer fits. The arithmetic logic unit (ALU) reports **OVERFLOW**, register A becomes 0, and the program starts over. Real processors record the overflow in a carry bit and keep calculating; the mini CPU restarts to make it visible.


## Programs

Four programs are ready in memory, and each shows something different. Switching on the board: double-click BOOT or serial `1`–`4`. On the [web page](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=en#kap7) play buttons ▶ jump to the points of the lessons in the running emulation.

### 1 – Powers of two (default)

The default program doubles A every round and outputs the result: 1, 2, 4 … 128. In the bit pattern of the output a single 1 moves to the left (`0000 0001`, `0000 0010`, `0000 0100` …) – in binary, doubling means shifting all bits one place to the left. 128 + 128 no longer fits into 8 bits, so OVERFLOW follows and the program restarts. Every instruction of this program is explained step by step in chapter 6.

```
0  LDA 1     ; A = 1
1  OUT       ; output
2  STA 15    ; RAM[15] = A
3  ADD 15    ; B = RAM[15], A = A + B  → A doubles
4  JMP 1
F  0         ; data cell
```

### 2 – Countdown

Counts down from 100 to 0 in steps of ten; one round takes almost two minutes. New compared with the powers of two: a start value from memory, subtraction and an overflow below zero.

```
0  ADD 14    ; A = 0 + 100
1  OUT       ; output
2  SUB 15    ; A = A - 10
3  JMP 1
E  100       ; data cell
F  10        ; data cell
```

#### 01 Start value from memory

Register A starts at 0. `LDA 100` is not possible: the instruction only has room for a 4-bit operand, i.e. 15 at most. That is why 100 sits in data cell E (hexadecimal for 14), and the program starts with `ADD 14` (add the value at address 14).

Watch the **memory address register** (MAR): it receives the address 14, then 100 travels over the data bus into register B, and the **arithmetic logic unit** (ALU) calculates 0 + 100. From now on A holds 100.

> **Key point:** Numbers above 15 always come from memory – the instruction itself only has 4 bits to spare.

#### 02 Subtract

`SUB 15` (subtract the value at address 15) fetches the 10 from cell F into register B. In the third execute step (T6) the arithmetic logic unit (ALU) calculates A − B and now shows “−” instead of “+”.

Then `JMP 1` jumps back to `OUT`: the output shows 100, 90, 80 … 10, 0. The loop consists of just three instructions; `ADD 14` only runs once at the start.

> **Key point:** Which calculation the ALU performs is decided by the **control unit** (CU) from the opcode: `0111` means add, `1000` subtract.

#### 03 Below zero

After 0 the next result would be −10. The mini CPU knows no negative numbers; its range is 0 to 255: the arithmetic logic unit (ALU) reports **OVERFLOW**, and the program starts over.

Register A then holds 246. The 8 bits “wrap around backwards”, like an odometer turned back below 000: 256 − 10 = 246.

> **Key point:** Real processors use exactly this wrap-around for negative numbers (two’s complement): there the bit pattern of 246 stands for −10.

### 3 – Zigzag +4/−2

Alternately plus 4 and minus 2: the output shows 4, 2, 6, 4, 8, 6 … and so rises by 2 per round. Only after about 36 minutes does it reach 255 and overflow.

```
0  ADD 14    ; A = A + 4
1  OUT       ; output
2  SUB 15    ; A = A - 2
3  OUT       ; output
4  JMP 0
E  4         ; data cell
F  2         ; data cell
```

#### 01 Two data cells

`ADD 14` reads the 4 from cell E, `SUB 15` the 2 from cell F. So the **memory address register** (MAR) switches between 14 and 15 every round, and in memory (RAM) one data cell or the other lights up in turn.

In the **arithmetic logic unit** (ALU) “+” and “−” alternate. Register B always holds the value last fetched from memory: sometimes 4, sometimes 2.

> **Key point:** With every memory access, the memory address register shows which cell is meant – for instructions as well as for data.

#### 02 Back to the start

The loop has two `OUT` instructions, one after the plus and one after the minus. That way both intermediate results appear in the output.

`JMP 0` (jump to address 0) sets the **program counter** (PC) to 0. Unlike the countdown, the first instruction is part of the loop here: every round starts again with `ADD 14`.

> **Key point:** Where a jump points decides which instructions repeat – and which run only once at the start.

### 4 – The program from the reel

Line by line the program from the Instagram video: the output counts in steps of three, 8, 11, 14 … 254. It needs no data cells at all.

```
0  LDA 5     ; A = 5
1  LDB 3     ; B = 3
2  ADD       ; A = A + B
3  OUT       ; output = A
4  JMP 2
```

#### 01 Load two registers

`LDA 5` and `LDB 3` (load A, load B) load their number straight from the operand into register A or B. The value travels from the **instruction register** (IR) over the internal bus, without a detour through memory.

This only works with small numbers from 0 to 15, because the operand has 4 bits. In return each load needs just one execute step.

> **Key point:** A value that sits in the instruction itself is called an **immediate** value. It saves the memory access.

#### 02 Add without an address

`ADD` (opcode `0011`) has no operand: it calculates with whatever is already in A and B. That is why there is only one execute step (T4), and the **memory address register** (MAR) is not involved.

B keeps the 3 forever, A grows by 3 every round. `JMP 2` jumps back to `ADD`; the two loads only run once.

> **Key point:** Compare with `ADD 15` from the powers of two: three execute steps instead of one, because there the value first has to be fetched from memory.

#### 03 Overflow at 257

After 254 would come 257, which does not fit into 8 bits. The **arithmetic logic unit** (ALU) reports **OVERFLOW**, A becomes 257 − 256 = 1, and the program starts over.

It takes more than 80 rounds to get there, a good twelve minutes. The play button fast-forwards straight to it.

> **Key point:** An overflow is not a calculation error but a limit of the width: with 16 bits it would go up to 65,535.

## Background
The mini CPU is based on the **SAP-1** (“Simple-As-Possible”) from Malvino & Brown’s
textbook *Digital Computer Electronics*, made popular by Ben Eater’s 8-bit breadboard
computer. Architecture, instruction cycle, differences from the original and sources:
[docs/SAP-1.en.md](docs/SAP-1.en.md).

## Origin and licences

### Licence
**MIT licence**, © 2026 Christian Holz (file [`LICENSE`](LICENSE), English text with a German translation).

> Use, modification and distribution are permitted, including commercially – the copyright notice must be kept.

### Idea and model
- **Idea:** [Instagram reel by robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/) – many thanks!
  This version is written entirely from scratch.
- **CPU:** modeled on the **SAP-1** from *Digital Computer Electronics* by Malvino & Brown.

### Components used
| Component | Used for | Licence |
|---|---|---|
| LovyanGFX | Graphics library in the firmware; drawing routines also in the browser emulation | FreeBSD |
| Spleen (Frederic Cambus) | Pixel font on the display (5×8 and 8×16) | BSD-2-Clause (`mini_cpu/LICENSE.Spleen`) |
| Raleway | Font of the web flasher page (via Google Fonts) | SIL Open Font License 1.1 |
| ESP Web Tools | Installing from the browser (web flasher, German texts added) | Apache License 2.0 |

© Christian Holz
