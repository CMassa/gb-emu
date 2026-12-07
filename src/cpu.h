#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include "mmu.h"

const uint8_t FLAG_Z = 0x80; // Zero flag
const uint8_t FLAG_N = 0x40; // Substraction flag (BCD)
const uint8_t FLAG_H = 0x20; // Half Cary flag (BCD)
const uint8_t FLAG_C = 0x10; // Carry flag

struct CPU {

    MMU& mmu;
    uint8_t a = 0, f = 0, b = 0, c = 0, d = 0, e = 0, h = 0, l = 0;
    uint16_t sp = 0, pc = 0;
    bool ime = false; // Interrupt Master Enable
    bool imePending = false;
    bool halted = false;
    bool trace = false;

    CPU(MMU& m) : mmu(m) {}

    uint16_t af();
    void setAF(uint16_t v);

    uint16_t bc();
    void setBC(uint16_t v);

    uint16_t de();
    void setDE(uint16_t v);

    uint16_t hl();
    void setHL(uint16_t v);

    bool getFlag(uint8_t flag);
    void setFlag(uint8_t flag, bool on);

    void reset();
    void setTrace(bool trace);
    void printState();

    uint8_t fetch8();
    uint16_t fetch16();

    int step();
    int execute(uint8_t op);

    uint8_t getReg8(int i);
    void setReg8(int i, uint8_t v);
    uint16_t getReg16(int i);
    void setReg16(int i, uint16_t v);

    bool condition(int cc);

    void push16(uint16_t v);
    uint16_t pop16();

    void alu(int op, uint8_t v);

    int executeCB(uint8_t op);

    int handleInterrupts();
};
