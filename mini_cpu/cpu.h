// CPU-Logik der Mini-CPU (SAP-1-artig) – komplett unabhängig von der Grafik.
//
// Die CPU arbeitet in Phasen (Mikroschritten). Jeder Aufruf von step() führt
// genau eine Phase aus und liefert einen CpuState, der alles beschreibt, was
// die Grafik zeichnen muss: Phase, Erklärtext, Operation in der Control Unit,
// aktive Bauteile, aktive Leitung und den übertragenen Wert.
//
// Ablauf pro Befehl (wie im Original-Reel):
//   TICK     clock edge rises        Taktflanke
//   PC       PC sends addr 03        PC -> RAM (ADDR-Bus)
//   FETCH    RAM -> IR: ADD          RAM -> IR (DATA-Bus)
//   DECODE   CU reads opcode         Control Unit liest den Befehl
//   EXECUTE  A = A + B               Befehl ausführen
//   PC + 1   next instruction        PC zählt hoch
//   JUMP     next addr 02            ... oder bei JMP: Sprungziel -> PC
//
// Hinweis: Anders als beim echten SAP-1 zählt der PC wie im Reel erst am Ende
// des Befehls hoch. Das ist für Zuschauer leichter zu verfolgen.
#pragma once
#include <stdint.h>

// 4-Bit-Opcodes (obere 4 Bit des Befehlsbytes)
enum class Opcode : uint8_t {
  NOP = 0x0,
  LDA = 0x1,   // A = Operand
  LDB = 0x2,   // B = Operand
  ADD = 0x3,   // A = A + B
  OUT = 0x4,   // OUT = A
  JMP = 0x5,   // PC = Operand
};

struct Instruction {
  Opcode  op;
  uint8_t operand;   // untere 4 Bit (0..15)
};

const char* mnemonic(Opcode op);
bool        hasOperand(Opcode op);
uint8_t     encode(const Instruction& ins);   // (op << 4) | operand

enum class Phase : uint8_t { Tick, Pc, Fetch, Decode, Execute, PcInc, Jump, Overflow };
const char* phaseName(Phase p);

// Bauteile als Bitmaske, damit mehrere gleichzeitig aktiv sein können
enum Part : uint16_t {
  PART_NONE = 0,
  PART_PC   = 1 << 0,
  PART_RAM  = 1 << 1,
  PART_IR   = 1 << 2,
  PART_CU   = 1 << 3,
  PART_A    = 1 << 4,
  PART_B    = 1 << 5,
  PART_ALU  = 1 << 6,
  PART_OUT  = 1 << 7,
  PART_CLK  = 1 << 8,   // Taktgeber / Chip-Gehäuse (TICK)
};

// Welche Leitung in der aktuellen Phase Daten transportiert
enum class Transfer : uint8_t {
  None,
  PcToRam,   // ADDR-Bus
  RamToIr,   // DATA-Bus
  IrToA,
  IrToB,
  AluToA,
  AToOut,
  IrToPc,
};

struct Registers {
  uint8_t pc  = 0;   // 4 Bit
  uint8_t a   = 0;
  uint8_t b   = 0;
  uint8_t out = 0;
  uint8_t ir  = 0;   // komplettes Befehlsbyte
};

struct CpuState {
  Registers regs;                    // Registerinhalt NACH der Phase
  Registers prev;                    // Registerinhalt VOR der Phase (für Animationen)
  Phase     phase     = Phase::Tick;
  Phase     prevPhase = Phase::Tick; // für den Überblend-Effekt des Phasenworts
  char      text[24]  = "ready";     // Erklärzeile unter dem Phasenwort
  char      op[12]    = "";          // Operation in der Control Unit ("A = A + B")
  bool      showOp    = false;       // op in der CU anzeigen (DECODE, EXECUTE)
  uint16_t  active    = PART_NONE;   // Bitmaske aus Part
  Transfer  transfer  = Transfer::None;
  uint8_t   value     = 0;           // Wert, der über die Leitung wandert
  uint8_t   ramAddr   = 0;           // hervorgehobene RAM-Zeile
  bool      overflow  = false;       // ADD hat übergelaufen
  bool      reset     = false;       // diese Phase beginnt nach einem Neustart
  uint32_t  cycle     = 0;           // Anzahl ausgeführter Phasen
};

class Cpu {
public:
  Cpu(const Instruction* program, uint8_t length, bool restartOnOverflow);

  void reset();                     // alles auf 0, nächste Phase = TICK
  const CpuState& step();           // eine Phase ausführen
  const CpuState& state() const { return state_; }

  const Instruction* program() const { return program_; }
  uint8_t programLength() const { return length_; }
  Instruction instructionAt(uint8_t addr) const;  // außerhalb des Programms: NOP

private:
  void decode();
  void execute();

  const Instruction* program_;
  uint8_t   length_;
  bool      restartOnOverflow_;
  bool      pendingReset_ = false;
  Phase     next_ = Phase::Tick;
  Registers regs_;
  CpuState  state_;
};
