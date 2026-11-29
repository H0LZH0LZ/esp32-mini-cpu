// CPU-Logik der Mini-CPU (SAP-1-artig) – komplett unabhängig von der Grafik.
//
// Die CPU arbeitet in Mikroschritten. Jeder Aufruf von step() führt genau
// einen Mikroschritt (= einen Takt) aus und liefert einen CpuState, der alles
// beschreibt, was die Grafik zeichnen muss: Phase, Erklärtext, aktive
// Bauteile, aktive Leitung und den übertragenen Wert.
//
//   FETCH   F1  PC -> RAM-Adresse   (ADDR-Bus)
//           F2  RAM -> IR           (DATA-Bus)
//           F3  PC++
//   EXECUTE EX  je nach Befehl (bei JMP heißt die Phase JUMP)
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

enum class Phase : uint8_t { Fetch, Execute, Jump, Overflow };
const char* phaseName(Phase p);

enum class MicroStep : uint8_t { F1_PcToAddr, F2_RamToIr, F3_PcInc, Execute };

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
};

// Welche Leitung im aktuellen Schritt Daten transportiert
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
  Registers regs;        // Registerinhalt NACH dem Schritt
  Registers prev;        // Registerinhalt VOR dem Schritt (für Animationen)
  Phase     phase    = Phase::Fetch;
  MicroStep step     = MicroStep::F1_PcToAddr;
  const char* tag    = "--";       // "F1", "F2", "F3", "EX"
  char      text[24] = "ready";    // Kurzerklärung für das Display
  uint16_t  active   = PART_NONE;  // Bitmaske aus Part
  Transfer  transfer = Transfer::None;
  uint8_t   value    = 0;          // Wert, der über die Leitung wandert
  uint8_t   ramAddr  = 0;          // hervorgehobene RAM-Zeile
  bool      overflow = false;      // ADD hat übergelaufen
  bool      reset    = false;      // dieser Schritt beginnt nach einem Neustart
  uint32_t  cycle    = 0;          // Anzahl ausgeführter Mikroschritte
};

class Cpu {
public:
  Cpu(const Instruction* program, uint8_t length, bool restartOnOverflow);

  void reset();                     // alles auf 0, nächster Schritt = F1
  const CpuState& step();           // einen Mikroschritt ausführen
  const CpuState& state() const { return state_; }

  const Instruction* program() const { return program_; }
  uint8_t programLength() const { return length_; }
  Instruction instructionAt(uint8_t addr) const;  // außerhalb des Programms: NOP

private:
  void executeInstruction();

  const Instruction* program_;
  uint8_t   length_;
  bool      restartOnOverflow_;
  bool      pendingReset_ = false;
  MicroStep next_ = MicroStep::F1_PcToAddr;
  Registers regs_;
  CpuState  state_;
};
