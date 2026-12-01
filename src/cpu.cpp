#include "cpu.h"

uint16_t CPU::af() {
    return (a << 8) | f;
}

void CPU::setAF(uint16_t v) {
    a = v >> 8;
    f = v & 0xF0;
}

uint16_t CPU::bc() {
    return (b << 8) | c;
}

void CPU::setBC(uint16_t v) {
    b = v >> 8;
    c = v & 0xFF;
}

uint16_t CPU::de() {
    return (d << 8) | e;
}

void CPU::setDE(uint16_t v) {
    d = v >> 8;
    e = v & 0xFF;
}

uint16_t CPU::hl() {
    return (h << 8) | l;
}

void CPU::setHL(uint16_t v) {
    h = v >> 8;
    l = v & 0xFF;
}

bool CPU::getFlag(uint8_t flag) {
    return (f & flag) != 0;
}

void CPU::setFlag(uint8_t flag, bool on) {
    if (on) f |= flag;
    else f &= ~flag;
}

void CPU::reset() {
    setAF(0x01B0);
    setBC(0x0013);
    setDE(0x00D8);
    setHL(0x014D);
    sp = 0xFFFE;
    pc = 0x0100;
}

void CPU::printState() {
    // Prints state on Gameboy Doctor format
    printf("A:%02X F:%02X B:%02X C:%02X D:%02X E:%02X H:%02X L:%02X SP:%04X PC:%04X PCMEM:%02X,%02X,%02X,%02X\n",
        a, f, b, c, d, e, h, l, sp, pc,
        mmu.read(pc), mmu.read(pc + 1), mmu.read(pc + 2), mmu.read(pc + 3));
}

uint8_t CPU::fetch8() {
    uint8_t value = mmu.read(pc);
    ++pc;
    return value;
}

uint16_t CPU::fetch16() {
    uint8_t lo = fetch8();
    uint8_t hi = fetch8();
    return hi << 8 | lo;
}

int CPU::step() {
    uint8_t op = fetch8();
    switch(op) {
        case 0x00: return 4; // NOP
        default:
            printf("Unknown opcode %02X at %04X\n", op, pc - 1);
            exit(1);
    }
}

uint8_t CPU::getReg8(int i) {
    switch (i) {
        case 0: return b;
        case 1: return c;
        case 2: return d;
        case 3: return e;
        case 4: return h;
        case 5: return l;
        case 6: return mmu.read(hl());
        default: return a;
    }
}

void CPU::setReg8(int i, uint8_t v) {
    switch (i) {
        case 0: b = v; break;
        case 1: c = v; break;
        case 2: d = v; break;
        case 3: e = v; break;
        case 4: h = v; break;
        case 5: l = v; break;
        case 6: mmu.write(hl(), v); break;
        default: a = v; break;
    }
}

uint16_t CPU::getReg16(int i) {
    switch (i) {
        case 0: return bc();
        case 1: return de();
        case 2: return hl();
        default: return sp;
    }
}

void CPU::setReg16(int i, uint16_t v) {
    switch (i) {
        case 0: setBC(v); break;
        case 1: setDE(v); break;
        case 2: setHL(v); break;
        default: sp = v; break;
    }
}