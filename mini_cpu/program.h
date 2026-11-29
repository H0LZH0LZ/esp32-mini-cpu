// Das Programm im RAM der Mini-CPU.
//
// Einfach hier ändern: max. 16 Befehle (4-Bit-Adressen), Operand 0..15.
// Verfügbare Befehle: LDA n, LDB n, ADD, OUT, JMP n, NOP
#pragma once
#include "cpu.h"

static const Instruction PROGRAM[] = {
  { Opcode::LDA, 5 },   // 0: A = 5
  { Opcode::LDB, 3 },   // 1: B = 3
  { Opcode::ADD, 0 },   // 2: A = A + B
  { Opcode::OUT, 0 },   // 3: OUT = A
  { Opcode::JMP, 2 },   // 4: PC = 2
};

static constexpr uint8_t PROGRAM_LENGTH = sizeof(PROGRAM) / sizeof(PROGRAM[0]);
static_assert(PROGRAM_LENGTH >= 1 && PROGRAM_LENGTH <= 16, "RAM hat 16 Adressen");
