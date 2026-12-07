#include "cpu.h"
#include <stdio.h>

const char* mnemonic(Opcode op) {
  switch (op) {
    case Opcode::LDA:  return "LDA";
    case Opcode::LDB:  return "LDB";
    case Opcode::ADD:  return "ADD";
    case Opcode::OUT:  return "OUT";
    case Opcode::JMP:  return "JMP";
    case Opcode::STA:  return "STA";
    case Opcode::SUB:  return "SUB";
    case Opcode::ADDM: return "ADD";   // ADD mit Adresse: im Display am Operanden erkennbar
    default:           return "NOP";
  }
}

bool hasOperand(Opcode op) {
  switch (op) {
    case Opcode::LDA: case Opcode::LDB: case Opcode::JMP:
    case Opcode::STA: case Opcode::ADDM: case Opcode::SUB:
      return true;
    default:
      return false;
  }
}

const char* phaseName(Phase p) {
  switch (p) {
    case Phase::Tick:     return "TICK";
    case Phase::Pc:       return "PC";
    case Phase::Fetch:    return "FETCH";
    case Phase::Decode:   return "DECODE";
    case Phase::Execute:  return "EXECUTE";
    case Phase::PcInc:    return "PC + 1";
    case Phase::Jump:     return "JUMP";
    case Phase::Idle:     return "IDLE";
    case Phase::Overflow: return "OVERFLOW";
  }
  return "?";
}

Cpu::Cpu(const Program& program, CpuMode mode, bool restartOnOverflow)
    : program_(&program), mode_(mode), restartOnOverflow_(restartOnOverflow) {
  reset();
}

void Cpu::load(const Program& program) {
  program_ = &program;
  reset();
}

void Cpu::setMode(CpuMode mode) {
  mode_ = mode;
  reset();
}

void Cpu::reset() {
  regs_ = Registers{};
  for (uint8_t i = 0; i < program_->count; i++) {
    regs_.ram[program_->cells[i].addr & 0x0F] = program_->cells[i].value;
  }
  pendingReset_ = false;
  state_        = CpuState{};
  state_.mode   = mode_;
  state_.regs   = regs_;
  state_.prev   = regs_;
  startInstruction();
}

// ------------------------------------------------------------------ Planung
void Cpu::push(Kind k, MicroOp op) {
  if (qLen_ < MAX_STEPS) queue_[(qHead_ + qLen_++) % MAX_STEPS] = Step{k, op};
}

// Fetch ist für jeden Befehl gleich
void Cpu::startInstruction() {
  qHead_ = qLen_ = 0;
  tCount_ = 0;
  execCount_ = 0;
  if (mode_ == CpuMode::Reel) {
    push(Kind::Tick);
    push(Kind::PcToMar);
    push(Kind::Fetch);
  } else {                      // SAP-1: T1 PC -> MAR, T2 PC + 1, T3 RAM -> IR
    push(Kind::PcToMar);
    push(Kind::PcInc);
    push(Kind::Fetch);
  }
}

// Nach dem Fetch steht der Befehl im IR: passende Execute-Schritte einplanen
void Cpu::planExecute() {
  const Opcode op = Opcode(regs_.ir >> 4);
  const bool sap = mode_ == CpuMode::Sap1;
  MicroOp ops[3];
  int n = 0;
  switch (op) {
    case Opcode::LDA:  ops[n++] = MicroOp::IrToA; break;
    case Opcode::LDB:  ops[n++] = MicroOp::IrToB; break;
    case Opcode::ADD:  ops[n++] = MicroOp::AluToA; break;
    case Opcode::OUT:  ops[n++] = MicroOp::AToOut; break;
    case Opcode::JMP:  ops[n++] = MicroOp::IrToPc; break;
    case Opcode::STA:  ops[n++] = MicroOp::IrToMar; ops[n++] = MicroOp::AToRam; break;
    case Opcode::SUB:
    case Opcode::ADDM: ops[n++] = MicroOp::IrToMar; ops[n++] = MicroOp::RamToB; ops[n++] = MicroOp::AluToA; break;
    default: break;   // NOP
  }

  if (sap) {
    // T4..T6: Operation (ohne eigene DECODE-Phase, die CU dekodiert nebenbei)
    describeOperation();
    for (int i = 0; i < 3; i++) {
      if (i < n) push(Kind::Exec, ops[i]);
      else       push(Kind::Idle);
    }
  } else {
    push(Kind::Decode);
    if (n == 0) push(Kind::Exec, MicroOp::None);      // NOP: CU zeigt "NOP"
    for (int i = 0; i < n; i++) push(Kind::Exec, ops[i]);
    if (op == Opcode::JMP) push(Kind::Jump);   // Phase JUMP statt PC + 1 (wie im Original)
    else                   push(Kind::PcInc);
  }
}

// ------------------------------------------------------------------ Ausführung
const CpuState& Cpu::step() {
  CpuState& s = state_;
  s.reset     = false;
  s.prevPhase = s.phase;

  // Neustart nach Überlauf: RAM neu laden, Register löschen, Befehl von vorn
  if (pendingReset_) {
    const Phase keep = s.phase;
    reset();
    s.prevPhase = keep;
    s.reset     = true;
  }
  if (qLen_ == 0) startInstruction();

  const Step st = queue_[qHead_];
  qHead_ = (qHead_ + 1) % MAX_STEPS;
  qLen_--;

  s.prev     = regs_;
  s.overflow = false;
  s.transfer = Transfer::None;
  s.active   = PART_NONE;
  s.mode     = mode_;
  s.tState   = (mode_ == CpuMode::Sap1) ? ++tCount_ : reelTState(st);

  apply(st);
  if (st.kind == Kind::Fetch) planExecute();

  s.regs = regs_;
  s.cycle++;
  return s;
}

void Cpu::apply(const Step& st) {
  CpuState& s = state_;
  switch (st.kind) {
    case Kind::Tick:
      // Taktflanke: ein neuer Befehl beginnt
      s.phase  = Phase::Tick;
      s.active = PART_CLK;
      s.showOp = false;
      snprintf(s.text, sizeof(s.text), "clock edge rises");
      break;

    case Kind::PcToMar:
      // Der PC legt seine Adresse über den ADDR-Bus ins MAR
      regs_.mar  = regs_.pc;
      s.phase    = Phase::Pc;
      s.active   = PART_PC | PART_MAR | PART_RAM;
      s.transfer = Transfer::PcToMar;
      s.value    = regs_.pc;
      s.showOp   = false;
      snprintf(s.text, sizeof(s.text), "PC sends addr %02u", regs_.pc);
      break;

    case Kind::Fetch: {
      // Der RAM liefert den Befehl an der Adresse im MAR über den DATA-Bus ins IR
      regs_.ir = regs_.ram[regs_.mar];
      const Opcode op = Opcode(regs_.ir >> 4);
      s.phase    = Phase::Fetch;
      s.active   = PART_MAR | PART_RAM | PART_IR;
      s.transfer = Transfer::RamToIr;
      s.value    = regs_.ir;
      if (hasOperand(op)) snprintf(s.text, sizeof(s.text), "RAM -> IR: %s %u", mnemonic(op), regs_.ir & 0x0F);
      else                snprintf(s.text, sizeof(s.text), "RAM -> IR: %s", mnemonic(op));
      break;
    }

    case Kind::Decode:
      // Die Control Unit liest den Opcode und zeigt, was passieren wird
      describeOperation();
      s.phase  = Phase::Decode;
      s.active = PART_IR | PART_CU;
      snprintf(s.text, sizeof(s.text), "CU reads opcode");
      break;

    case Kind::PcInc:
      // PC zeigt auf den nächsten Befehl (4 Bit, bricht bei 16 um)
      regs_.pc = (regs_.pc + 1) & 0x0F;
      s.phase  = Phase::PcInc;
      s.active = PART_PC;
      s.value  = regs_.pc;
      if (mode_ == CpuMode::Reel) s.showOp = false;
      snprintf(s.text, sizeof(s.text), "next instruction");
      break;

    case Kind::Jump:
      // Reel: nach dem Sprung (EXECUTE hat das Ziel schon in den PC geladen)
      s.phase  = Phase::Jump;
      s.active = PART_PC;
      s.value  = regs_.pc;
      s.showOp = false;
      snprintf(s.text, sizeof(s.text), "next addr %02u", regs_.pc);
      break;

    case Kind::Idle:
      // SAP-1: nicht benötigter T-Zustand
      s.phase = Phase::Idle;
      snprintf(s.text, sizeof(s.text), "no operation");
      break;

    case Kind::Exec:
      s.phase  = Phase::Execute;
      s.showOp = true;
      applyMicroOp(st.op);
      break;
  }
}

void Cpu::applyMicroOp(MicroOp op) {
  CpuState& s = state_;
  const uint8_t operand = regs_.ir & 0x0F;

  switch (op) {
    case MicroOp::None:          // nur die CU arbeitet (JMP im Reel-Modus, NOP)
      s.active = PART_IR | PART_CU;
      snprintf(s.text, sizeof(s.text), "%s", s.op);
      break;

    case MicroOp::IrToA:
      regs_.a    = operand;
      s.active   = PART_IR | PART_CU | PART_A;
      s.transfer = Transfer::IrToA;
      s.value    = operand;
      snprintf(s.text, sizeof(s.text), "A = %u", operand);
      break;

    case MicroOp::IrToB:
      regs_.b    = operand;
      s.active   = PART_IR | PART_CU | PART_B;
      s.transfer = Transfer::IrToB;
      s.value    = operand;
      snprintf(s.text, sizeof(s.text), "B = %u", operand);
      break;

    case MicroOp::AluToA: {
      s.subtract = Opcode(regs_.ir >> 4) == Opcode::SUB;
      const int result = s.subtract ? int(regs_.a) - regs_.b : int(regs_.a) + regs_.b;
      regs_.a    = uint8_t(result);         // 8 Bit: bricht bei 256 bzw. unter 0 um
      s.active   = PART_CU | PART_A | PART_B | PART_ALU;
      s.transfer = Transfer::AluToA;
      s.value    = regs_.a;
      if (result > 0xFF || result < 0) {
        s.overflow = true;
        s.phase    = Phase::Overflow;
        if (result < 0) snprintf(s.text, sizeof(s.text), "%d < 0 -> A = %u", result, regs_.a);
        else            snprintf(s.text, sizeof(s.text), "%d > 255 -> A = %u", result, regs_.a);
        if (restartOnOverflow_) pendingReset_ = true;
      } else {
        snprintf(s.text, sizeof(s.text), s.subtract ? "A = A - B" : "A = A + B");
      }
      break;
    }

    case MicroOp::AToOut:
      regs_.out  = regs_.a;
      s.active   = PART_CU | PART_A | PART_OUT;
      s.transfer = Transfer::AToOut;
      s.value    = regs_.a;
      snprintf(s.text, sizeof(s.text), "OUT = A");
      break;

    case MicroOp::IrToPc:
      // Reel: Teil von EXECUTE (Paket IR -> PC wie im Original), danach folgt
      // die Phase JUMP. SAP-1: T4 heißt gleich JUMP.
      regs_.pc   = operand;
      s.active   = PART_IR | PART_CU | PART_PC;
      s.transfer = Transfer::IrToPc;
      s.value    = operand;
      if (mode_ == CpuMode::Sap1) {
        s.phase = Phase::Jump;
        snprintf(s.text, sizeof(s.text), "next addr %02u", operand);
      } else {
        snprintf(s.text, sizeof(s.text), "%s", s.op);
      }
      break;

    case MicroOp::IrToMar:
      // Der Operand ist eine RAM-Adresse: ab ins MAR
      regs_.mar  = operand;
      s.active   = PART_IR | PART_CU | PART_MAR | PART_RAM;
      s.transfer = Transfer::IrToMar;
      s.value    = operand;
      snprintf(s.text, sizeof(s.text), "IR -> MAR: %02u", operand);
      break;

    case MicroOp::AToRam:
      regs_.ram[regs_.mar] = regs_.a;
      s.active   = PART_CU | PART_A | PART_MAR | PART_RAM;
      s.transfer = Transfer::AToRam;
      s.value    = regs_.a;
      snprintf(s.text, sizeof(s.text), "A -> RAM[%u]", regs_.mar);
      break;

    case MicroOp::RamToB:
      regs_.b    = regs_.ram[regs_.mar];
      s.active   = PART_CU | PART_MAR | PART_RAM | PART_B;
      s.transfer = Transfer::RamToB;
      s.value    = regs_.b;
      snprintf(s.text, sizeof(s.text), "RAM[%u] -> B", regs_.mar);
      break;
  }
}

// Kurzbeschreibung der Operation für die Control Unit (max. 9 Zeichen, passt in die CU)
void Cpu::describeOperation() {
  CpuState& s = state_;
  const Opcode  op      = Opcode(regs_.ir >> 4);
  const uint8_t operand = regs_.ir & 0x0F;
  switch (op) {
    case Opcode::LDA:  snprintf(s.op, sizeof(s.op), "A = %u", operand); break;
    case Opcode::LDB:  snprintf(s.op, sizeof(s.op), "B = %u", operand); break;
    case Opcode::ADD:  snprintf(s.op, sizeof(s.op), "A = A + B"); break;   // max. 9 Zeichen (5 px) in der CU
    case Opcode::OUT:  snprintf(s.op, sizeof(s.op), "OUT = A"); break;
    case Opcode::JMP:  snprintf(s.op, sizeof(s.op), "PC = %u", operand); break;
    case Opcode::STA:  snprintf(s.op, sizeof(s.op), "M[%u] = A", operand); break;
    case Opcode::ADDM: snprintf(s.op, sizeof(s.op), "A+=M[%u]", operand); break;
    case Opcode::SUB:  snprintf(s.op, sizeof(s.op), "A-=M[%u]", operand); break;
    default:           snprintf(s.op, sizeof(s.op), "NOP"); break;
  }
  s.showOp = true;
}

// Reel-Modus: Welchem T-Zustand des echten SAP-1 entspricht die Phase?
// PC = T1, PC + 1 = T2, FETCH = T3, Execute-Teilschritte = T4..T6 (JUMP lädt den
// PC wie beim SAP-1 in T4). TICK, DECODE und der reine CU-Schritt bei JMP/NOP
// gibt es beim SAP-1 nicht -> 0 (kein Kästchen leuchtet).
// So sieht man, dass das Reel die Reihenfolge umstellt: T1, T3, T4..., T2.
uint8_t Cpu::reelTState(const Step& st) {
  switch (st.kind) {
    case Kind::PcToMar: return 1;
    case Kind::PcInc:   return 2;
    case Kind::Fetch:   execCount_ = 0; return 3;
    case Kind::Exec:
      if (st.op == MicroOp::None) return 0;
      return uint8_t(4 + (execCount_ < 2 ? execCount_++ : 2));
    default:            return 0;
  }
}
