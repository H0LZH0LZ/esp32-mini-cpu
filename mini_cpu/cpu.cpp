#include "cpu.h"
#include <stdio.h>

const char* mnemonic(Opcode op) {
  switch (op) {
    case Opcode::LDA: return "LDA";
    case Opcode::LDB: return "LDB";
    case Opcode::ADD: return "ADD";
    case Opcode::OUT: return "OUT";
    case Opcode::JMP: return "JMP";
    default:          return "NOP";
  }
}

bool hasOperand(Opcode op) {
  return op == Opcode::LDA || op == Opcode::LDB || op == Opcode::JMP;
}

uint8_t encode(const Instruction& ins) {
  return (uint8_t(ins.op) << 4) | (ins.operand & 0x0F);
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
    case Phase::Overflow: return "OVERFLOW";
  }
  return "?";
}

Cpu::Cpu(const Instruction* program, uint8_t length, bool restartOnOverflow)
    : program_(program), length_(length), restartOnOverflow_(restartOnOverflow) {
  reset();
}

void Cpu::reset() {
  regs_         = Registers{};
  next_         = Phase::Tick;
  pendingReset_ = false;
  state_        = CpuState{};
  state_.regs   = regs_;
  state_.prev   = regs_;
}

Instruction Cpu::instructionAt(uint8_t addr) const {
  if (addr < length_) return program_[addr];
  return Instruction{Opcode::NOP, 0};
}

const CpuState& Cpu::step() {
  CpuState& s = state_;
  s.reset     = false;
  s.prevPhase = s.phase;

  // Neustart nach Überlauf: Register löschen, dann normal mit TICK weiter
  if (pendingReset_) {
    regs_         = Registers{};
    next_         = Phase::Tick;
    pendingReset_ = false;
    s.reset       = true;
  }

  s.prev     = regs_;
  s.overflow = false;
  s.transfer = Transfer::None;
  s.active   = PART_NONE;
  s.phase    = next_;

  switch (next_) {
    case Phase::Tick:
      // Taktflanke: ein neuer Befehl beginnt
      s.active = PART_CLK;
      s.showOp = false;
      snprintf(s.text, sizeof(s.text), "clock edge rises");
      next_ = Phase::Pc;
      break;

    case Phase::Pc:
      // Der PC legt seine Adresse auf den ADDR-Bus
      s.ramAddr  = regs_.pc;
      s.active   = PART_PC | PART_RAM;
      s.transfer = Transfer::PcToRam;
      s.value    = regs_.pc;
      snprintf(s.text, sizeof(s.text), "PC sends addr %02u", regs_.pc);
      next_ = Phase::Fetch;
      break;

    case Phase::Fetch: {
      // Der RAM liefert den Befehl an dieser Adresse über den DATA-Bus ins IR
      const Instruction ins = instructionAt(s.ramAddr);
      regs_.ir   = encode(ins);
      s.active   = PART_RAM | PART_IR;
      s.transfer = Transfer::RamToIr;
      s.value    = regs_.ir;
      if (hasOperand(ins.op)) snprintf(s.text, sizeof(s.text), "RAM -> IR: %s %u", mnemonic(ins.op), ins.operand);
      else                    snprintf(s.text, sizeof(s.text), "RAM -> IR: %s", mnemonic(ins.op));
      next_ = Phase::Decode;
      break;
    }

    case Phase::Decode:
      decode();
      next_ = Phase::Execute;
      break;

    case Phase::Execute:
      execute();
      next_ = (Opcode(regs_.ir >> 4) == Opcode::JMP) ? Phase::Jump : Phase::PcInc;
      break;

    case Phase::PcInc:
      // PC zeigt auf den nächsten Befehl (4 Bit, bricht bei 16 um)
      regs_.pc = (regs_.pc + 1) & 0x0F;
      s.active = PART_PC;
      s.showOp = false;
      s.value  = regs_.pc;
      snprintf(s.text, sizeof(s.text), "next instruction");
      next_ = Phase::Tick;
      break;

    case Phase::Jump: {
      // Sprungziel aus dem IR in den PC laden
      const uint8_t target = regs_.ir & 0x0F;
      regs_.pc   = target;
      s.active   = PART_IR | PART_PC;
      s.showOp   = false;
      s.transfer = Transfer::IrToPc;
      s.value    = target;
      snprintf(s.text, sizeof(s.text), "next addr %02u", target);
      next_ = Phase::Tick;
      break;
    }

    case Phase::Overflow:   // wird nur als Anzeige-Phase von execute() gesetzt
      next_ = Phase::PcInc;
      break;
  }

  s.regs = regs_;
  s.cycle++;
  return s;
}

// DECODE: Die Control Unit liest den Opcode und zeigt, was passieren wird
void Cpu::decode() {
  CpuState& s = state_;
  const Opcode  op      = Opcode(regs_.ir >> 4);
  const uint8_t operand = regs_.ir & 0x0F;

  switch (op) {
    case Opcode::LDA: snprintf(s.op, sizeof(s.op), "A = %u", operand); break;
    case Opcode::LDB: snprintf(s.op, sizeof(s.op), "B = %u", operand); break;
    case Opcode::ADD: snprintf(s.op, sizeof(s.op), "A = A + B"); break;
    case Opcode::OUT: snprintf(s.op, sizeof(s.op), "OUT = A"); break;
    case Opcode::JMP: snprintf(s.op, sizeof(s.op), "PC = %u", operand); break;
    default:          snprintf(s.op, sizeof(s.op), "NOP"); break;
  }
  s.showOp = true;
  s.active = PART_IR | PART_CU;
  snprintf(s.text, sizeof(s.text), "CU reads opcode");
}

// EXECUTE: Befehl ausführen. Der Erklärtext ist die Operation selbst.
void Cpu::execute() {
  CpuState& s = state_;
  const Opcode  op      = Opcode(regs_.ir >> 4);
  const uint8_t operand = regs_.ir & 0x0F;
  snprintf(s.text, sizeof(s.text), "%s", s.op);

  switch (op) {
    case Opcode::LDA:
      regs_.a    = operand;
      s.active   = PART_IR | PART_CU | PART_A;
      s.transfer = Transfer::IrToA;
      s.value    = operand;
      break;

    case Opcode::LDB:
      regs_.b    = operand;
      s.active   = PART_IR | PART_CU | PART_B;
      s.transfer = Transfer::IrToB;
      s.value    = operand;
      break;

    case Opcode::ADD: {
      const uint16_t sum = uint16_t(regs_.a) + regs_.b;
      regs_.a    = uint8_t(sum);            // 8 Bit: bricht bei 256 um
      s.active   = PART_CU | PART_A | PART_B | PART_ALU;
      s.transfer = Transfer::AluToA;
      s.value    = regs_.a;
      if (sum > 0xFF) {
        s.overflow = true;
        s.phase    = Phase::Overflow;
        snprintf(s.text, sizeof(s.text), "%u > 255 -> A = %u", sum, regs_.a);
        if (restartOnOverflow_) pendingReset_ = true;
      }
      break;
    }

    case Opcode::OUT:
      regs_.out  = regs_.a;
      s.active   = PART_CU | PART_A | PART_OUT;
      s.transfer = Transfer::AToOut;
      s.value    = regs_.a;
      break;

    case Opcode::JMP:
      // Die CU entscheidet nur – geladen wird der PC in der Phase JUMP
      s.active = PART_IR | PART_CU;
      break;

    default:
      s.active = PART_CU;
      break;
  }
}
