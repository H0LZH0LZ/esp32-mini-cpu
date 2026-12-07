// CPU-Logik der Mini-CPU (SAP-1-artig) – komplett unabhängig von der Grafik.
//
// Die CPU arbeitet in Phasen (Mikroschritten). Jeder Aufruf von step() führt
// genau eine Phase aus und liefert einen CpuState, der alles beschreibt, was
// die Grafik zeichnen muss: Phase, Erklärtext, Operation in der Control Unit,
// aktive Bauteile, aktive Leitung, übertragener Wert, Register und RAM.
//
// Zwei Ablauf-Modi:
//
// Reel-Modus (wie im Instagram-Vorbild, Standard):
//   TICK     clock edge rises        Taktflanke
//   PC       PC sends addr 03        PC -> MAR (ADDR-Bus)
//   FETCH    RAM -> IR: ADD 15       RAM[MAR] -> IR (DATA-Bus)
//   DECODE   CU reads opcode         Control Unit liest den Befehl
//   EXECUTE  (1-3 Teilschritte)      Befehl ausführen, z. B. IR -> MAR, RAM -> B, ALU -> A
//   PC + 1   next instruction        PC zählt hoch (erst am Befehlsende)
//   JUMP     next addr 02            ... oder bei JMP: Sprungziel -> PC
//
// SAP-1-Modus (echte Reihenfolge nach Malvino, immer 6 T-Zustände):
//   T1 PC -> MAR, T2 PC + 1, T3 RAM -> IR, T4-T6 Ausführung (leere T = IDLE)
#pragma once
#include <stdint.h>

// 4-Bit-Opcodes (obere 4 Bit des Befehlsbytes)
enum class Opcode : uint8_t {
  NOP  = 0x0,
  LDA  = 0x1,   // LDA n     A = n (Wert direkt, wie im Reel)
  LDB  = 0x2,   // LDB n     B = n (Wert direkt)
  ADD  = 0x3,   // ADD       A = A + B
  OUT  = 0x4,   // OUT       OUT = A
  JMP  = 0x5,   // JMP n     PC = n
  STA  = 0x6,   // STA addr  RAM[addr] = A
  ADDM = 0x7,   // ADD addr  B = RAM[addr], A = A + B (wie beim SAP-1)
  SUB  = 0x8,   // SUB addr  B = RAM[addr], A = A - B (wie beim SAP-1)
};

const char* mnemonic(Opcode op);     // ADDM heißt im Display ebenfalls "ADD"
bool        hasOperand(Opcode op);

// Eine Zelle im RAM-Abbild eines Programms: Befehl oder Datenwert
struct RamCell {
  uint8_t addr;
  uint8_t value;   // Befehlsbyte (op << 4 | operand) oder Datenwert
  bool    data;    // true = Datenzelle (wird als Zahl angezeigt)
};

// Hilfsfunktionen zum Schreiben von Programmen (program.h)
constexpr RamCell INS(uint8_t addr, Opcode op, uint8_t operand = 0) {
  return RamCell{addr, uint8_t((uint8_t(op) << 4) | (operand & 0x0F)), false};
}
constexpr RamCell DAT(uint8_t addr, uint8_t value) { return RamCell{addr, value, true}; }

struct Program {
  const char*    name;
  const RamCell* cells;     // aufsteigend nach Adresse sortiert
  uint8_t        count;
};

enum class CpuMode : uint8_t { Reel, Sap1 };

enum class Phase : uint8_t { Tick, Pc, Fetch, Decode, Execute, PcInc, Jump, Idle, Overflow };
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
  PART_MAR  = 1 << 9,
};

// Welche Leitung in der aktuellen Phase Daten transportiert
enum class Transfer : uint8_t {
  None,
  PcToMar,   // ADDR-Bus: PC -> MAR -> RAM
  IrToMar,   // Operand als Adresse: IR -> MAR -> RAM
  RamToIr,   // DATA-Bus: RAM -> IR
  RamToB,    // DATA-Bus: RAM -> (durch IR) -> Bus -> B
  AToRam,    // A -> Bus -> (durch IR) -> DATA-Bus -> RAM
  IrToA,
  IrToB,
  AluToA,
  AToOut,
  IrToPc,
};

struct Registers {
  uint8_t pc  = 0;   // 4 Bit
  uint8_t mar = 0;   // 4 Bit
  uint8_t a   = 0;
  uint8_t b   = 0;
  uint8_t out = 0;
  uint8_t ir  = 0;   // komplettes Befehlsbyte
  uint8_t ram[16] = {};
};

struct CpuState {
  Registers regs;                    // Register und RAM NACH der Phase
  Registers prev;                    // ... VOR der Phase (für Animationen)
  CpuMode   mode      = CpuMode::Reel;
  Phase     phase     = Phase::Tick;
  Phase     prevPhase = Phase::Tick; // für den Überblend-Effekt des Phasenworts
  uint8_t   tState    = 0;           // SAP-1-Modus: 1..6, Reel-Modus: 0
  char      text[24]  = "ready";     // Erklärzeile unter dem Phasenwort
  char      op[12]    = "";          // Operation in der Control Unit ("A = A + B")
  bool      showOp    = false;       // op in der CU anzeigen
  uint16_t  active    = PART_NONE;   // Bitmaske aus Part
  Transfer  transfer  = Transfer::None;
  uint8_t   value     = 0;           // Wert, der über die Leitung wandert
  bool      subtract  = false;       // ALU rechnet A - B (Anzeige "-" statt "+")
  bool      overflow  = false;       // ADD hat übergelaufen
  bool      reset     = false;       // diese Phase beginnt nach einem Neustart
  bool      halted    = false;       // (reserviert)
  uint32_t  cycle     = 0;           // Anzahl ausgeführter Phasen
};

class Cpu {
public:
  Cpu(const Program& program, CpuMode mode, bool restartOnOverflow);

  void load(const Program& program);   // Programm laden und neu starten
  void setMode(CpuMode mode);          // Modus wechseln und neu starten
  void reset();                        // RAM neu laden, Register 0, nächste Phase = Befehlsanfang
  const CpuState& step();              // eine Phase ausführen
  const CpuState& state() const { return state_; }

  const Program& program() const { return *program_; }
  CpuMode mode() const { return mode_; }

private:
  // Ein geplanter Mikroschritt
  enum class Kind : uint8_t { Tick, PcToMar, Fetch, Decode, Exec, PcInc, Jump, Idle };
  enum class MicroOp : uint8_t { None, IrToA, IrToB, AluToA, AToOut, IrToPc, IrToMar, AToRam, RamToB };
  struct Step { Kind kind; MicroOp op; };

  void startInstruction();             // Fetch-Schritte einplanen
  void planExecute();                  // nach dem Fetch: Execute-Schritte einplanen
  void push(Kind k, MicroOp op = MicroOp::None);
  void apply(const Step& st);
  void applyMicroOp(MicroOp op);
  void describeOperation();            // s.op aus dem IR erzeugen

  const Program* program_;
  CpuMode   mode_;
  bool      restartOnOverflow_;
  bool      pendingReset_ = false;
  Registers regs_;
  CpuState  state_;

  static constexpr int MAX_STEPS = 10;
  Step      queue_[MAX_STEPS];
  uint8_t   qHead_ = 0, qLen_ = 0;
  uint8_t   tCount_ = 0;               // SAP-1: Zähler T1..T6
  uint8_t   execCount_ = 0;            // Reel: Anzahl bisheriger Execute-Teilschritte (T4, T5, T6)
  uint8_t   reelTState(const Step& st); // Reel-Phase -> entsprechender SAP-1-T-Zustand (0 = keiner)
};
