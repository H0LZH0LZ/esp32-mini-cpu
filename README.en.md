# Mini CPU

🇩🇪 [Deutsch](README.md) · 🇬🇧 **English**

An animated mini CPU on a 1.47" display: watch a SAP-1-style processor run a small
program live – clock, program counter, RAM, registers, ALU and output, step by step
(TICK → PC → FETCH → DECODE → EXECUTE → PC + 1).

![Animation: the mini CPU computing powers of two (from the emulation, real time)](docs/mini_cpu.gif)

**[Project page with browser installation](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=en)**

> **Status:** tested on the device (ESP32-S3-LCD-1.47 and T-Display-S3). On the ESP32-C6 the chip, LED and button are checked, the display of the test board is broken.

## Features

> Recreation of this [Instagram reel by robochacha.pk](https://www.instagram.com/reel/DfaD4hCOQoc/),
> adapted to a 1.47" display in landscape orientation.

- **A living CPU:** clock, program counter, RAM, registers, ALU and output, with moving data packets
- **Four programs:** powers of two, countdown, zigzag and the program from the reel
- **Two sequences:** reel mode and SAP-1 mode with six T-states, plus single step and slow motion
- **Emulation in the browser:** the demo runs right on the project page, with the same code as on the board (WebAssembly)
- **[Web interface on the board](#web-interface-on-the-board):** shows the display live, controls the CPU from your phone and explains every step in plain sentences, with lessons that follow along, settings and up to 8 Wi-Fi networks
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
| [Waveshare ESP32-C3-LCD-1.47](https://docs.waveshare.com/ESP32-C3-LCD-1.47) * | ESP32-C3, 4 MB flash | USB-C |
| [Waveshare ESP32-C5-LCD-1.47](https://docs.waveshare.com/ESP32-C5-LCD-1.47) * | ESP32-C5, 4 MB flash | USB-C |
| [Waveshare ESP32-S3-LCD-1.47B](https://docs.waveshare.com/ESP32-S3-LCD-1.47B) * | ESP32-S3R8, 16 MB flash, 8 MB PSRAM | USB-C |
| [Waveshare ESP32-S3-Touch-LCD-1.47](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.47) * | ESP32-S3R8, 16 MB flash, 8 MB PSRAM | USB-C |
| [Waveshare ESP32-C6-Touch-LCD-1.47](https://docs.waveshare.com/ESP32-C6-Touch-LCD-1.47) * | ESP32-C6, 8 MB flash | USB-C |

\* Firmware is built as well but not yet tested on the device.

Waveshare: 1.47" display (172×320; ST7789, JD9853 on the touch versions – touch is not used), microSD, BOOT button,
RGB LED (not on the C3 and the touch versions). On the C3, display CS, reset and backlight are driven by an I2C port expander.
LILYGO T-Display-S3: 1.9" display (ST7789, 170×320, 8-bit parallel bus), two buttons, no RGB LED –
the picture is the same, minus one empty pixel row at the top and bottom. **Tested on the device.**

## Installation

**Quick start:** two pages for printing, [English](docs/Quick-start.pdf) and [German](docs/Schnellstart.pdf)

**In the browser (easiest):** open the [project page](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=en#kap2) in Chrome or Edge on a PC, no Arduino software needed. The page
detects ESP32-S3, -C3, -C5 and -C6 itself. Boards that share a chip (T-Display-S3, S3-LCD-1.47B, the touch versions) are listed separately in the board selection.

**With the Arduino IDE:**
| Setting | ESP32-S3-LCD-1.47 | ESP32-C6-LCD-1.47 | LILYGO T-Display-S3 |
|---|---|---|---|
| Board | ESP32S3 Dev Module | ESP32C6 Dev Module | LilyGo T-Display-S3 |
| USB CDC On Boot | Enabled | Enabled | Enabled |
| Flash Size | 16MB | (default) | (default) |
| PSRAM | OPI PSRAM | – | (default) |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) | (default) | 16M Flash (3MB APP/9.9MB FATFS) |

ESP32-C3/C5-LCD-1.47: board **ESP32C3 Dev Module** or **ESP32C5 Dev Module**, USB CDC On Boot Enabled,
Partition Scheme **Huge APP**. For S3-LCD-1.47B, S3-Touch-LCD-1.47 and C6-Touch-LCD-1.47 use the S3 or C6 settings
and uncomment the matching `#define` line at the top of `mini_cpu/board.h`.

Then open `mini_cpu/mini_cpu.ino` and upload. If the S3 refuses to flash: hold BOOT,
plug in the stick, release BOOT.

**With PlatformIO:** clone the repository, then depending on the board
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

**With PowerShell (Windows, detects the board itself):** plug in the board, then in the repo folder run
```
.\tools\flash.ps1
```
The script finds the port, detects ESP32-S3, -C3, -C5 or -C6 via esptool and builds with the
matching settings. For boards that share a chip pass `-Chip`: `tdisplays3` (LILYGO T-Display-S3),
`esp32s3b` (S3-LCD-1.47B), `esp32s3touch`, `esp32c6touch`, e.g. `.\tools\flash.ps1 -Chip tdisplays3`. If Windows reports that running scripts is disabled:
```
powershell -ExecutionPolicy Bypass -File .\tools\flash.ps1
```

## Operation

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
| Wi-Fi info screen (hotspot, password, addresses) | press three times (T-Display-S3: also KEY) | – |
| Wi-Fi status and address of the web interface | – | `W` |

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

### Web interface on the board

The board serves its own web page. It shows the display live, controls the CPU from your phone (next step, run/stop,
slow motion, program, reel/SAP-1) and explains every step in plain sentences. It also shows the last steps and the
lessons for the running program: the lesson for the current step is highlighted and scrolls into view by itself in slow
motion and single-step mode (**Follow along**). In addition:

- **Settings** – start program, sequence (reel/SAP-1) and slow motion at power-on, brightness of display and RGB LED,
  language of the Wi-Fi info screen. They take effect at once and are saved.
- **Wi-Fi** – up to 8 home networks (the strongest is used), network scan, delete, password for the hotspot.
- **Status**, **Log** (messages as on the serial console) and **Reset** (settings, restart, erase everything).

1. The board always runs its own hotspot **ESP32-Mini-CPU** (no password by default, like the
   [text display](https://github.com/H0LZH0LZ/esp32-textdisplay)). Join it with your phone – the page opens by itself
   (otherwise **http://192.168.4.1**). The mini CPU needs no internet.
2. Optionally enter your home network under **Wi-Fi**. Your phone then stays in your home network and reaches the page
   at **http://mini-cpu.local**; the hotspot stays on anyway.
   Several boards on the same network number themselves: the first is called `mini-cpu-1.local`, the second `mini-cpu-2.local`. The first one also answers to `mini-cpu.local`.
3. **Pressing BOOT three times** (on the T-Display-S3 also **KEY**) shows hotspot, password, addresses and IP on the
   display. Any button closes the info screen. The address is also printed on the serial console (command `W`).

Home network passwords stay on the board and are never shown. The page loads nothing from the internet; the live picture is
drawn by a small emulation in the browser that follows the board step by step.

[Demo of the web interface](https://h0lzh0lz.github.io/esp32-mini-cpu/demo/?lang=en) – there the browser emulation
answers instead of the board. Wi-Fi can be switched off in `mini_cpu/config.h` (`WEB_ENABLED`).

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

## Program 1: Powers of two

A processor does not run a program all at once but in many small steps that always repeat. Here you follow the program “powers of two” instruction by instruction: how the CPU fetches, decodes and executes an instruction. The program sits in memory on the left (`LDA 1`, `OUT`, `STA 15`, `ADD 15`, `JMP 1`). It calculates 1, 2, 4, 8 … and shows every number in the output on the right.

**Every instruction runs through the same round: clock, address, fetch, decode, execute, count on. Only the execute part depends on the instruction.**

```
0  LDA 1     ; A = 1
1  OUT       ; output
2  STA 15    ; RAM[15] = A
3  ADD 15    ; B = RAM[15], A = A + B  → A doubles
4  JMP 1
F  0         ; data cell
```

*Try it:* on the [web page](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=en#kap6) the play button ▶ jumps to the point of each lesson in the running emulation. On the board via serial: `1` loads the program, `T` turns on single step, `N` moves one step on.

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

## Program 2: Countdown

The countdown counts down from 100 to 0 in steps of ten; one round takes almost two minutes. Along the way it shows how the CPU fetches numbers from memory that are too big for an instruction, how it subtracts and what happens when a result drops below zero.

**Large numbers live in memory, not in the instruction – the CPU fetches them via the memory address register.**

```
0  ADD 14    ; A = 0 + 100
1  OUT       ; output
2  SUB 15    ; A = A - 10
3  JMP 1
E  100       ; data cell
F  10        ; data cell
```

*Try it:* on the [web page](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=en#kap7) the play button ▶ jumps to the point of each lesson in the running emulation. On the board via serial: `2` loads the program, `T` turns on single step, `N` moves one step on.

### 01 Clock and address

The CPU works to a clock: every rising clock edge (**TICK**) starts the next step, and the clock wave (CLOCK) rolls along the top. To its left, **T1–T6** show the timing steps of an instruction (T-states). Press “Next step”: every press is exactly one step.

In the next step the **program counter** (PC, cyan) sends the address 00 over the **address bus** (ADDR) into the **memory address register** (MAR). **Memory** (RAM) then marks cell 0, which holds the first instruction: `ADD 14`.

Every instruction goes through the same round: clock, address, fetch into the **instruction register** (IR), decode by the **control unit** (CU), execute and count on (PC + 1). Only the execute part depends on the instruction – and that is what the following lessons are about.

> **Key point:** Normally a step takes 500 ms, four times as long in slow motion. A real processor manages billions of clock cycles per second – the sequence is the same.

### 02 Large start value

The first instruction is `ADD 14` (add the value at address 14). During fetch it travels from **memory** (RAM) over the **data bus** (DATA) into the **instruction register** (IR). There it appears as the bit pattern `0111 1110`: opcode `0111` for “add from memory”, operand `1110` = 14.

Why not simply `LDA 100`? The operand has only 4 bits, so 15 at most. 100 does not fit into the instruction. That is why it sits in data cell E (hexadecimal for 14), at the bottom of the memory list.

Register A starts at 0. Adding 100 to it leaves 100 in A – the same effect as a load, just via a detour through memory. Tricks like this are typical when an instruction set is small.

> **Key point:** Numbers above 15 always come from memory – the instruction itself only has 4 bits to spare.

### 03 Address for the data

After decoding in the **control unit** (CU), execution begins. First sub-step (T4): the operand 14 goes from the **instruction register** (IR) into the **memory address register** (MAR) – on the display, up along the inner edge of the chip.

As soon as the address arrives, **memory** (RAM) marks cell E. A moment ago the memory address register pointed at the instruction at address 00; now it points at the data.

The memory address register is the gateway to memory: only the cell whose address it holds can be read or written. That is why every data access first needs a step of its own to bring the address there.

> **Key point:** An address instruction uses the memory address register twice: first to fetch the instruction, then for the data.

### 04 Fetch and calculate

T5: 100 travels from cell E over the **data bus** (DATA) into **register B**. Here B is only a buffer: the **arithmetic logic unit** (ALU) can only calculate with A and B, not directly with memory.

Next step – T6: A and B send their values into the arithmetic logic unit. It shows “+” and calculates 0 + 100; the result goes back to register A in green.

Watch the registers: until the data packet arrives they still show the old value, then the new one flashes briefly. That way you see exactly when a value changes.

> **Key point:** Three execute steps for one addition: set the address, fetch the value, calculate. With an immediate value it would be just one.

### 05 Output

After **PC + 1** the **program counter** (PC) is at 01; the next instruction is `OUT`. It copies the value from register A into the **output register** (OUT); the packet is yellow.

The large digit on the right now shows 100, with the bit pattern `0110 0100` below. 100 = 64 + 32 + 4: exactly those places hold the ones.

`OUT` needs no operand and only one execute step (T4). The output register keeps its value until the next `OUT` – even if A changes in the meantime. So the CPU keeps calculating while the display stays put.

> **Key point:** The output register is the link to the outside world. In a real computer a screen or an interface might be attached there.

### 06 Subtract

The third instruction, `SUB 15` (subtract the value at address 15), starts exactly like `ADD 14`: address 15 into the **memory address register** (MAR), then the 10 from cell F into register B.

Only the third execute step (T6) is different: the **arithmetic logic unit** (ALU) shows “−” and calculates A − B = 100 − 10 = 90.

How does the arithmetic logic unit know whether to add or subtract? The **control unit** (CU) recognised it from the opcode while decoding: `0111` means add, `1000` subtract. It switches the arithmetic logic unit accordingly.

> **Key point:** An arithmetic logic unit can do several kinds of calculation. Which one applies is decided by the control unit from the opcode.

### 07 The loop

`JMP 1` (jump to address 1) writes 1 into the **program counter** (PC); the packet is cyan. Instead of PC + 1 comes **JUMP**, with a sign above the PC.

So the next instruction is `OUT` at address 1 again, not `ADD 14` at address 0. The loop consists only of `OUT`, `SUB 15` and `JMP 1`: output, subtract 10, go back.

`ADD 14` therefore runs only once, right at the start. This is called initialisation: setting start values before the actual work in the loop begins. A round takes 20 steps, i.e. 10 seconds; after ten rounds 0 is reached.

> **Key point:** The jump target decides what belongs to the loop. Everything before it runs only once.

### 08 Below zero

After the output 0, `SUB 15` subtracts 10 once more. The result would be −10, but the mini CPU knows no negative numbers – its range is 0 to 255. The **arithmetic logic unit** (ALU) reports **OVERFLOW**.

Register A then holds 246. The 8 bits “wrap around backwards”, like an odometer turned back below 000: 256 − 10 = 246.

Next step: the mini CPU resets everything – program counter, registers and output are back at 0 – and the countdown starts again with `ADD 14`.

> **Key point:** Real processors use exactly this wrap-around for negative numbers (two’s complement): there the bit pattern of 246 stands for −10.

### Common question: why doesn’t the countdown simply stop at 0?

That would need a conditional jump, such as “jump if A is zero”. The mini CPU only knows the unconditional `JMP`, which always jumps. The SAP-1 it is modelled on has no conditional jump either; only its successor SAP-2 adds instructions like `JZ` (jump if zero). Here the overflow plays the role of the end.

## Program 3: Zigzag +4/−2

Alternately plus 4 and minus 2: the output shows 4, 2, 6, 4, 8, 6 … and so rises by 2 per round. Along the way it shows two data cells, two outputs per round and a jump right back to the start.

**A loop can contain several calculations – the CPU simply works through them in order.**

```
0  ADD 14    ; A = A + 4
1  OUT       ; output
2  SUB 15    ; A = A - 2
3  OUT       ; output
4  JMP 0
E  4         ; data cell
F  2         ; data cell
```

*Try it:* on the [web page](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=en#kap8) the play button ▶ jumps to the point of each lesson in the running emulation. On the board via serial: `3` loads the program, `T` turns on single step, `N` moves one step on.

### 01 Clock and address

The CPU works to a clock: every rising clock edge (**TICK**) starts the next step, and the clock wave (CLOCK) rolls along the top. To its left, **T1–T6** show the timing steps of an instruction (T-states). Press “Next step”: every press is exactly one step.

In the next step the **program counter** (PC, cyan) sends the address 00 over the **address bus** (ADDR) into the **memory address register** (MAR). **Memory** (RAM) then marks cell 0, which holds the first instruction: `ADD 14`.

Every instruction goes through the same round: clock, address, fetch into the **instruction register** (IR), decode by the **control unit** (CU), execute and count on (PC + 1). Only the execute part depends on the instruction – and that is what the following lessons are about.

> **Key point:** Normally a step takes 500 ms, four times as long in slow motion. A real processor manages billions of clock cycles per second – the sequence is the same.

### 02 Plus four

The first instruction is `ADD 14` (add the value at address 14). After fetch and decode, the operand 14 goes from the **instruction register** (IR) into the **memory address register** (MAR); in **memory** (RAM) data cell E lights up.

It holds the 4. It travels over the data bus into register B, and the **arithmetic logic unit** (ALU) calculates 0 + 4. Register A now shows 4.

Every calculation with memory needs three execute steps (T4–T6): set the address, fetch the value, calculate. That it is 4 being added comes only from the number in the data cell – with a different number the program would behave completely differently.

> **Key point:** Data and program are separate: change only the number in cell E and the step size changes without touching a single instruction.

### 03 First output

`OUT` copies register A into the **output register** (OUT): the large digit shows 4, with `0000 0100` below.

Before that the **program counter** (PC) moved on to 01 with PC + 1. Afterwards it moves on to 02 – where the subtraction is waiting.

Look at the bit pattern: every number has exactly one representation in zeros and ones. In `0000 0100` the 1 is in the third place from the right, which stands for 2² = 4.

> **Key point:** Every place in the bit pattern is a power of two: 1, 2, 4, 8, 16, 32, 64, 128. Add up the places holding a 1 and you get the number.

### 04 Minus two

`SUB 15` (subtract the value at address 15) sends address 15 into the **memory address register** (MAR). This time cell F lights up in **memory** (RAM), not E.

The 2 travels into register B; the **arithmetic logic unit** (ALU) shows “−” and calculates 4 − 2 = 2.

Register B always holds the value last fetched from memory: sometimes 4, sometimes 2. It is overwritten by every address instruction – a working register that keeps nothing for long.

> **Key point:** With every memory access, the memory address register shows which cell is meant – for instructions as well as for data.

### 05 Second output

The fourth instruction is `OUT` once more: the **output register** (OUT) now shows 2.

A program may contain the same instruction several times. Here `OUT` sits at address 1 and at address 3, so that both intermediate results become visible – after the plus and after the minus.

Without the second output you would only see 4, 6, 8 … – the subtraction would still happen but stay invisible. What a program shows depends solely on where `OUT` is placed.

> **Key point:** Calculating and displaying are separate steps. The CPU only shows what an OUT instruction explicitly outputs.

### 06 Back to the start

`JMP 0` (jump to address 0) sets the **program counter** (PC) to 0; the packet is cyan. Instead of PC + 1 comes **JUMP**.

So the first instruction belongs to the loop too: every round starts again with `ADD 14`. No start values need to be set, because register A starts at 0 anyway.

A round has five instructions and 34 steps, i.e. 17 seconds. The two address instructions take 8 steps each, `OUT` and `JMP` 6 each.

> **Key point:** Where a jump points decides which instructions repeat – and which run only once at the start.

### 07 Second round

`ADD 14` again: address 14 into the **memory address register** (MAR), the 4 into register B. But this time register A already holds 2, from the end of the first round.

The **arithmetic logic unit** (ALU) calculates 2 + 4 = 6. The outputs 6 and 4 follow, and in the third round 8 and 6.

Per round +4 − 2 = +2: the output jumps back and forth but slowly rises overall. Register A is the program’s memory – it carries the result from one round to the next.

> **Key point:** A loop repeats the same instructions, but not the same values: whatever changes lives in the registers.

### 08 Overflow after 36 minutes

In round 127, A holds 252. `ADD 14` gives 256, which does not fit into 8 bits. The **arithmetic logic unit** (ALU) reports **OVERFLOW**, and A becomes 256 − 256 = 0.

The mini CPU then resets everything and starts again. At 34 steps of 500 ms per round, that takes about 36 minutes – the play button fast-forwards straight to it.

The overflow happens at the plus, not the minus. The highest output is 254 in round 126; then `SUB 15` takes away 2 more, and only the next plus overflows.

> **Key point:** The smaller the gain per round, the longer it takes until the overflow – the limit of 255 stays the same.

### Common question: why are 4 and 2 stored in memory rather than in the instruction?

The mini CPU only has immediate values for loading (`LDA`, `LDB`), not for calculating: `ADD` and `SUB` with an operand always fetch the value from memory. `LDB 4` plus `ADD` would work too, but costs one more instruction per calculation. The instruction set is deliberately small, because every new instruction needs its own opcode and its own steps in the control unit.

## Program 4: The program from the reel

Line by line the program from the Instagram video that inspired this project: the output counts in steps of three, 8, 11, 14 … 254. It needs no data cells at all; every number sits directly in the instructions.

**Small numbers may sit in the instruction itself – which saves the trip through memory.**

```
0  LDA 5     ; A = 5
1  LDB 3     ; B = 3
2  ADD       ; A = A + B
3  OUT       ; output = A
4  JMP 2
```

*Try it:* on the [web page](https://h0lzh0lz.github.io/esp32-mini-cpu/?lang=en#kap9) the play button ▶ jumps to the point of each lesson in the running emulation. On the board via serial: `4` loads the program, `T` turns on single step, `N` moves one step on.

### 01 Clock and address

The CPU works to a clock: every rising clock edge (**TICK**) starts the next step, and the clock wave (CLOCK) rolls along the top. To its left, **T1–T6** show the timing steps of an instruction (T-states). Press “Next step”: every press is exactly one step.

In the next step the **program counter** (PC, cyan) sends the address 00 over the **address bus** (ADDR) into the **memory address register** (MAR). **Memory** (RAM) then marks cell 0, which holds the first instruction: `LDA 5`.

Every instruction goes through the same round: clock, address, fetch into the **instruction register** (IR), decode by the **control unit** (CU), execute and count on (PC + 1). Only the execute part depends on the instruction – and that is what the following lessons are about.

> **Key point:** Normally a step takes 500 ms, four times as long in slow motion. A real processor manages billions of clock cycles per second – the sequence is the same.

### 02 Load an immediate

The first instruction is `LDA 5` (load 5 into register A). During fetch it travels over the **data bus** (DATA) into the **instruction register** (IR) and appears there as `0001 0101`: opcode `0001` for LDA, operand `0101` = 5.

After decoding in the **control unit** (CU) comes a single execute step (T4): the 5 goes from the instruction register over the internal bus straight into **register A**.

The **memory address register** (MAR) is only needed to fetch the instruction, not for the data. The number travels along inside the instruction.

> **Key point:** A value that sits in the instruction itself is called an immediate. It saves the memory access.

### 03 Second register

`LDB 3` (load B) works the same way, just with register B as the target: opcode `0010`, operand `0011`. B now shows 3.

B often serves only as a buffer for values from **memory** (RAM). Here it is loaded on purpose and keeps the 3 until the end.

Immediates have a limit: the operand has 4 bits, so only numbers from 0 to 15 are possible. Larger numbers have to come from memory.

> **Key point:** Two loads, two registers: now both numbers the arithmetic logic unit works with are ready.

### 04 Add without an address

`ADD` (opcode `0011`) has no operand; the **instruction register** (IR) holds `0011 0000`. While decoding, the **control unit** (CU) types the operation `A = A + B`.

Next step – T4: A and B send their values into the **arithmetic logic unit** (ALU). It shows “+”, and the result 8 goes back to A in green.

Just one execute step: the value need not be fetched from memory first, it is already in B. An addition with a memory address such as `ADD 15` needs three – set the address, fetch the value, calculate.

> **Key point:** Calculating with registers is faster than calculating with memory. That is why real processors keep frequently used values in registers.

### 05 Output

`OUT` copies register A into the **output register** (OUT): the large digit shows 8, with `0000 1000` below.

The packet is yellow, the colour of the output register. Every building block has its fixed colour – memory, memory address register and output yellow, program counter cyan, registers violet – and whatever is idle is dimmed.

Then the **program counter** (PC) moves on to 04 with PC + 1. That is where the jump is.

> **Key point:** The output register keeps its value until the next OUT instruction.

### 06 Jump to ADD

`JMP 2` (jump to address 2) writes 2 into the **program counter** (PC). Instead of PC + 1 comes **JUMP**, with a sign above the PC.

So the two loads at addresses 0 and 1 run only once. The loop consists of `ADD`, `OUT` and `JMP 2` – three instructions, 18 steps, 9 seconds per round.

This is called initialisation: setting start values before the actual work in the loop begins. Here two instructions give registers A and B their start values.

> **Key point:** A jump is nothing more than a new value in the program counter.

### 07 Second round

`ADD` again: register A now holds 8, register B still 3. The **arithmetic logic unit** (ALU) calculates 8 + 3 = 11.

B is never overwritten, so exactly 3 is added every round: 8, 11, 14, 17 … The output counts in steps of three.

To understand the program, it is enough to follow the registers: A is the counter, B the step size. With `LDB 1` the program would count in ones.

> **Key point:** Same instructions, different start values – different behaviour. The instructions define how to calculate, the values what with.

### 08 Overflow at 257

After 254 would come 257, which does not fit into 8 bits. The **arithmetic logic unit** (ALU) reports **OVERFLOW**, and A becomes 257 − 256 = 1.

The mini CPU then resets everything and starts again with `LDA 5`. It takes 83 rounds, a good twelve minutes, to get there – the play button fast-forwards straight to it.

An overflow is not a calculation error but a limit of the width: with 16 bits it would go up to 65,535, with 32 bits to over four billion.

> **Key point:** Every register has a fixed width. Whatever goes beyond it is lost – or, as here, reported as an overflow.

### Common question: why does the program counter only count up at the end?

That is how the Instagram video shows it, and that is the default here (reel mode). In the real SAP-1 the program counter already counts up in T2, right after handing over its address – while the instruction is still being fetched. A jump then simply overwrites the increased value. On the board, serial `M` switches between the two sequences; the web page only shows reel mode.

## Background

The mini CPU is based on the **SAP-1** (“Simple-As-Possible”) from Malvino & Brown’s
textbook *Digital Computer Electronics*, made popular by Ben Eater’s 8-bit breadboard
computer. Architecture, instruction cycle, differences from the original and sources:
[docs/SAP-1.en.md](docs/SAP-1.en.md).

## Building it yourself

### Software

- Arduino IDE or arduino-cli
- Board package “esp32 by Espressif Systems” ≥ 3.0 (tested with 3.3.1)
- Library [LovyanGFX](https://github.com/lovyan03/LovyanGFX) ≥ 1.3 (older versions do not
  compile for the ESP32-S3 with core 3.3)

### Contents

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

### Customizing

- **Programs:** `mini_cpu/program.h` – instructions `LDA n`, `LDB n` (immediate value), `ADD`
  (A + B), `ADD addr` (B = RAM[addr], A = A + B), `SUB addr` (A = A − B), `STA addr`, `OUT`, `JMP n`, `NOP`;
  data cells with `DAT(address, value)`
- **Speed:** `PHASE_MS` in `mini_cpu/config.h` (default 0.5 s per phase)
- **Start:** `DEFAULT_PROGRAM` and `DEFAULT_MODE` in `mini_cpu/config.h`
- **Overflow:** `RESTART_ON_OVERFLOW` in `mini_cpu/config.h`

Code comments and serial help texts are in German.

### Version

The first digit shows the status: `0` not yet tested on the board, `1` tested, `2` tested and based on someone else’s project. The middle one counts larger changes, the last one smaller ones. It counts by itself: every commit that changes code or web pages raises it by one, pure text and documentation changes do not. For a larger change, set the base version `FIRMWARE_VERSION` in `mini_cpu/config.h` by hand, for example to `1.3.0`. `python3 tools/version.py` shows the current number.

## Origin and licenses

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
| Raleway | Font of the web flasher page | SIL Open Font License 1.1 |
| ESP Web Tools | Installing from the browser (web flasher, German texts added) | Apache License 2.0 |

© Christian Holz
