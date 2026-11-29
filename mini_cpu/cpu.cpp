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
    case Phase::Fetch:    return "FETCH";
    case Phase::Execute:  return "EXECUTE";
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
  next_         = MicroStep::F1_PcToAddr;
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
  s.reset = false;

  // Neustart nach Überlauf: Register löschen, dann normal mit F1 weiter
  if (pendingReset_) {
    regs_         = Registers{};
    next_         = MicroStep::F1_PcToAddr;
    pendingReset_ = false;
    s.reset       = true;
  }

  s.prev     = regs_;
  s.overflow = false;
  s.transfer = Transfer::None;
  s.active   = PART_NONE;
  s.step     = next_;

  switch (next_) {
    case MicroStep::F1_PcToAddr:
      // Der PC legt seine Adresse auf den ADDR-Bus
      s.phase   = Phase::Fetch;
      s.tag     = "F1";
      s.ramAddr = regs_.pc;
      s.active  = PART_PC | PART_RAM;
      s.transfer = Transfer::PcToRam;
      s.value   = regs_.pc;
      snprintf(s.text, sizeof(s.text), "PC sends addr %02u", regs_.pc);
      next_ = MicroStep::F2_RamToIr;
      break;

    case MicroStep::F2_RamToIr:
      // Der RAM liefert den Befehl an dieser Adresse über den DATA-Bus ins IR
      regs_.ir  = encode(instructionAt(s.ramAddr));
      s.phase   = Phase::Fetch;
      s.tag     = "F2";
      s.active  = PART_RAM | PART_IR;
      s.transfer = Transfer::RamToIr;
      s.value   = regs_.ir;
      snprintf(s.text, sizeof(s.text), "RAM -> IR");
      next_ = MicroStep::F3_PcInc;
      break;

    case MicroStep::F3_PcInc:
      // PC zeigt auf den nächsten Befehl (4 Bit, bricht bei 16 um)
      regs_.pc  = (regs_.pc + 1) & 0x0F;
      s.phase   = Phase::Fetch;
      s.tag     = "F3";
      s.active  = PART_PC;
      s.value   = regs_.pc;
      snprintf(s.text, sizeof(s.text), "PC = %02u", regs_.pc);
      next_ = MicroStep::Execute;
      break;

    case MicroStep::Execute:
      executeInstruction();
      next_ = MicroStep::F1_PcToAddr;
      break;
  }

  s.regs = regs_;
  s.cycle++;
  return s;
}

void Cpu::executeInstruction() {
  CpuState& s = state_;
  const Opcode  op      = Opcode(regs_.ir >> 4);
  const uint8_t operand = regs_.ir & 0x0F;

  s.phase = Phase::Execute;
  s.tag   = "EX";

  switch (op) {
    case Opcode::LDA:
      regs_.a    = operand;
      s.active   = PART_IR | PART_CU | PART_A;
      s.transfer = Transfer::IrToA;
      s.value    = operand;
      snprintf(s.text, sizeof(s.text), "A = %u", operand);
      break;

    case Opcode::LDB:
      regs_.b    = operand;
      s.active   = PART_IR | PART_CU | PART_B;
      s.transfer = Transfer::IrToB;
      s.value    = operand;
      snprintf(s.text, sizeof(s.text), "B = %u", operand);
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
      } else {
        snprintf(s.text, sizeof(s.text), "ALU: A + B = %u", regs_.a);
      }
      break;
    }

    case Opcode::OUT:
      regs_.out  = regs_.a;
      s.active   = PART_CU | PART_A | PART_OUT;
      s.transfer = Transfer::AToOut;
      s.value    = regs_.a;
      snprintf(s.text, sizeof(s.text), "A -> OUT");
      break;

    case Opcode::JMP:
      regs_.pc   = operand;
      s.phase    = Phase::Jump;
      s.active   = PART_IR | PART_CU | PART_PC;
      s.transfer = Transfer::IrToPc;
      s.value    = operand;
      snprintf(s.text, sizeof(s.text), "next addr %02u", operand);
      break;

    default:
      s.active = PART_CU;
      snprintf(s.text, sizeof(s.text), "NOP");
      break;
  }
}
