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