// Die Programme im RAM der Mini-CPU.
//
// Jede Zeile ist eine RAM-Zelle: INS(adresse, befehl, operand) oder
// DAT(adresse, wert). Max. 16 Zellen (4-Bit-Adressen), Operand 0..15.
// Die RAM-Anzeige zeigt nur die hier aufgeführten Zellen (max. 6 ohne Scrollen).
//
// Befehle: LDA n, LDB n (Wert direkt), ADD (A = A + B), OUT, JMP n,
//          STA addr (RAM[addr] = A), ADDM addr (im Display "ADD addr":
//          B = RAM[addr], A = A + B), NOP
#pragma once
#include "cpu.h"

// Programm 1 (Standard): Zweierpotenzen 1, 2, 4, ... 128.
// A verdoppelt sich, indem es sich selbst über den RAM addiert. Unter OUT
// wandert im Binärwert eine einzelne 1 nach links. 128 + 128 = 256 passt
// nicht mehr in 8 Bit -> OVERFLOW, dann Neustart.
static const RamCell PROG_POWERS[] = {
  INS(0,  Opcode::LDA, 1),     // A = 1
  INS(1,  Opcode::OUT),        // Ausgabe
  INS(2,  Opcode::STA, 15),    // RAM[15] = A
  INS(3,  Opcode::ADDM, 15),   // B = RAM[15], A = A + B  (verdoppelt A)
  INS(4,  Opcode::JMP, 1),     // nächste Runde
  DAT(15, 0),                  // Datenzelle x
};

// Programm 2: genau wie im Instagram-Reel. OUT zählt 8, 11, 14, ...
static const RamCell PROG_REEL[] = {
  INS(0, Opcode::LDA, 5),      // A = 5
  INS(1, Opcode::LDB, 3),      // B = 3
  INS(2, Opcode::ADD),         // A = A + B
  INS(3, Opcode::OUT),         // OUT = A
  INS(4, Opcode::JMP, 2),      // PC = 2
};

#define PROGRAM_ENTRY(name, cells) Program{name, cells, sizeof(cells) / sizeof(cells[0])}
static const Program PROGRAMS[] = {
  PROGRAM_ENTRY("powers of 2", PROG_POWERS),
  PROGRAM_ENTRY("reel demo", PROG_REEL),
};
static constexpr uint8_t PROGRAM_COUNT = sizeof(PROGRAMS) / sizeof(PROGRAMS[0]);
