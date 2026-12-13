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
    if (halted) {
        uint8_t pending = mmu.read(0xFFFF) & mmu.read(0xFF0F) & 0x1F; // IE & IF
        if (pending == 0) return 4; // Sleep
        halted = false;
    }
    int ic = handleInterrupts();
    if (ic > 0) return ic;
    bool enableAfter = imePending;
    uint8_t op = fetch8();
    int cycles = execute(op);

    if (enableAfter and imePending) { ime = true; imePending = false; }
    return cycles;
}

int CPU::execute(uint8_t op) {
    // LD r, r
    if (op >= 0x40 and op <= 0x7F and op != 0x76) { 
        int src = op & 7;
        int dst = (op >> 3) & 7;
        setReg8(dst, getReg8(src));
        return (src == 6 || dst == 6) ? 8 : 4;
    }

    // ALU opcodes (0x80 - 0xBF)
    if (op >= 0x80 and op <= 0xBF) {
        int r = op & 7;
        alu((op >> 3) & 7, getReg8(r));
        return (r == 6) ? 8 : 4;
    }

    switch(op) {
        case 0x00: return 4; // NOP
        case 0xC3: pc = fetch16(); return 16; // JP nn
        case 0x06: case 0x0E: case 0x16: case 0x1E: 
        case 0x26: case 0x2E: case 0x36: case 0x3E: { // LD r, n8
            int r = (op >> 3) & 7;
            setReg8(r, fetch8());
            return (r == 6) ? 12 : 8;
        }
        case 0x01: case 0x11: case 0x21: case 0x31: { // LD r, n16
            int r = (op >> 4) & 3;
            setReg16(r, fetch16());
            return 12;
        }
        case 0x02: mmu.write(bc(), a); return 8; // LD [BC], A
        case 0x12: mmu.write(de(), a); return 8; // LD [DE], A
        case 0x0A: a = mmu.read(bc()); return 8; // LD A, [BC]
        case 0x1A: a = mmu.read(de()); return 8; // LD A, [DE]
        case 0x22: mmu.write(hl(), a); setHL(hl() + 1); return 8; // LD [HL+], A
        case 0x32: mmu.write(hl(), a); setHL(hl() - 1); return 8; // LD [HL-], A
        case 0x2A: a = mmu.read(hl()); setHL(hl() + 1); return 8; // LD A, [HL+]
        case 0x3A: a = mmu.read(hl()); setHL(hl() - 1); return 8; // LD A, [HL-]
        case 0xE0: mmu.write(0xFF00 + fetch8(), a); return 12; // LDH [a8], A
        case 0xF0: a = mmu.read(0xFF00 + fetch8()); return 12; // LDH A, [a8]
        case 0xE2: mmu.write(0xFF00 + c, a); return 8; // LD [C], A
        case 0xF2: a = mmu.read(0xFF00 + c); return 8; // LD A, [C]
        case 0xEA: mmu.write(fetch16(), a); return 16; // LD [a16], A
        case 0xFA: a = mmu.read(fetch16()); return 16; // LD A, [a16]
        case 0x08: { // LD [a16], SP
            uint16_t addr = fetch16();
            mmu.write(addr, sp & 0xFF);
            mmu.write(addr + 1, sp >> 8);
            return 20;
        }
        case 0xF9: sp = hl(); return 8; // LD SP, HL
        case 0x04: case 0x0C: case 0x14: case 0x1C:
        case 0x24: case 0x2C: case 0x34: case 0x3C: { // INC r
            int r = (op >> 3) & 7;
            uint8_t old = getReg8(r);
            uint8_t result = old + 1;
            setReg8(r, result);
            setFlag(FLAG_Z, result == 0);
            setFlag(FLAG_N, false);
            setFlag(FLAG_H, (old & 0xF) == 0xF);
            return (r == 6) ? 12 : 4;
        }
        case 0x05: case 0x0D: case 0x15: case 0x1D:
        case 0x25: case 0x2D: case 0x35: case 0x3D: { // DEC r
            int r = (op >> 3) & 7;
            uint8_t old = getReg8(r);
            uint8_t result = old - 1;
            setReg8(r, result);
            setFlag(FLAG_Z, result == 0);
            setFlag(FLAG_N, true);
            setFlag(FLAG_H, (old & 0xF) == 0);
            return (r == 6) ? 12 : 4;
        }
        case 0x03: case 0x13: case 0x23: case 0x33: { // INC rr
            int r = (op >> 4) & 3;
            setReg16(r, getReg16(r) + 1);
            return 8;
        }
        case 0x0B: case 0x1B: case 0x2B: case 0x3B: { // DEC rr
            int r = (op >> 4) & 3;
            setReg16(r, getReg16(r) - 1);
            return 8;
        }
        case 0x18: { // JR e8
            int8_t offset = (int8_t) fetch8();
            pc = pc + offset;
            return 12;
        }
        case 0x20: case 0x28: case 0x30: case 0x38: { // JR cc
            int cc = (op >> 3) & 3;
            int8_t offset = (int8_t) fetch8();
            if (condition(cc)) {
                pc = pc + offset;
                return 12;
            }
            return 8;
        }
        case 0xC2: case 0xCA: case 0xD2: case 0xDA: { // JP cc, a16
            int cc = (op >> 3) & 3;
            uint16_t addr = fetch16();
            if (condition(cc)) {
                pc = addr;
                return 16;
            }
            return 12;
        }
        case 0xE9: pc = hl(); return 4; // JP HL
        case 0xC5: case 0xD5: case 0xE5: case 0xF5: { // PUSH rr
            int r = (op >> 4) & 3;
            if (r == 3) push16(af());
            else push16(getReg16(r));
            return 16;
        }
        case 0xC1: case 0xD1: case 0xE1: case 0xF1: { // POP rr
            int r = (op >> 4) & 3;
            uint16_t v = pop16();
            if (r == 3) setAF(v);
            else setReg16(r, v);
            return 12;
        }
        case 0xCD: { // CALL a16
            uint16_t addr = fetch16();
            push16(pc);
            pc = addr;
            return 24;
        }
        case 0xC9: { // RET
            pc = pop16();
            return 16;
        }
        case 0xC4: case 0xCC: case 0xD4: case 0xDC: { // CALL cc, a16
            int cc = (op >> 3) & 3;
            uint16_t addr = fetch16();
            if (condition(cc)) {
                push16(pc);
                pc = addr;
                return 24;
            }
            return 12;
        }
        case 0xC0: case 0xC8: case 0xD0: case 0xD8: { // RET cc
            int cc = (op >> 3) & 3;
            if (condition(cc)) {
                pc = pop16();
                return 20;
            }
            return 8;
        }
        case 0xC7: case 0xCF: case 0xD7: case 0xDF: 
        case 0xE7: case 0xEF: case 0xF7: case 0xFF: { // RST
            push16(pc);
            pc = op & 0x38;
            return 16;
        }
        case 0xD9: { // RETI
            pc = pop16();
            ime = true;
            return 16;
        }
        case 0xC6: case 0xCE: case 0xD6: case 0xDE: 
        case 0xE6: case 0xEE: case 0xF6: case 0xFE: { // ALU_OP r, n8
            alu((op >> 3) & 7, fetch8()); 
            return 8;
        }
        case 0x09: case 0x19: case 0x29: case 0x39: { // ADD HL, rr
            uint16_t r = (op >> 4) & 3;
            uint16_t v = getReg16(r);
            setFlag(FLAG_N, false);
            setFlag(FLAG_H, ((hl() & 0xFFF) + (v & 0xFFF)) > 0xFFF);
            setFlag(FLAG_C, (hl() + v) > 0xFFFF);
            setHL(hl() + v);
            return 8;
        }
        case 0xE8: { // ADD SP, e8
            int8_t e = (int8_t) fetch8();
            uint8_t u = (uint8_t) e;
            setFlag(FLAG_Z, false);
            setFlag(FLAG_N, false);
            setFlag(FLAG_H, ((sp & 0xF) + (u & 0xF)) > 0xF);
            setFlag(FLAG_C, ((sp & 0xFF) + u) > 0xFF);
            uint16_t result = sp + e;
            sp = result;
            return 16;
        }
        case 0xF8: { // LD HL, SP+e8
            int8_t e = (int8_t) fetch8();
            uint8_t u = (uint8_t) e;
            setFlag(FLAG_Z, false);
            setFlag(FLAG_N, false);
            setFlag(FLAG_H, ((sp & 0xF) + (u & 0xF)) > 0xF);
            setFlag(FLAG_C, ((sp & 0xFF) + u) > 0xFF);
            uint16_t result = sp + e;
            setHL(result);
            return 12;
        }
        case 0x07: { // RLCA
            uint8_t out = a >> 7;
            a = (a << 1) | out;
            f = 0;
            setFlag(FLAG_C, out);
            return 4;
        }
        case 0x0F: { // RRCA
            uint8_t out = a << 7;
            a = out | (a >> 1);
            f = 0;
            setFlag(FLAG_C, out);
            return 4;
        }
        case 0x17: { // RLA
            uint8_t out = a >> 7;
            a = (a << 1) | getFlag(FLAG_C);
            f = 0;
            setFlag(FLAG_C, out);
            return 4;
        }
        case 0x1F: { // RRA
            uint8_t out = a << 7;
            a = getFlag(FLAG_C) << 7 | (a >> 1);
            f = 0;
            setFlag(FLAG_C, out);
            return 4;
        }
        case 0x2F: { // CPL
            a = ~a;
            setFlag(FLAG_N, true);
            setFlag(FLAG_H, true);
            return 4;
        }
        case 0x37: { // SCF
            setFlag(FLAG_N, false);
            setFlag(FLAG_H, false);
            setFlag(FLAG_C, true);
            return 4;
        }
        case 0x3F: { // CCF
            setFlag(FLAG_N, false);
            setFlag(FLAG_H, false);
            setFlag(FLAG_C, !getFlag(FLAG_C));
            return 4;
        }
        case 0x27: { // DAA
            if (!getFlag(FLAG_N)) {
                if (getFlag(FLAG_C) || a > 0x99) { a += 0x60; setFlag(FLAG_C, true); }
                if (getFlag(FLAG_H) || (a & 0x0F) > 0x09) { a += 0x06; }
            } else {
                if (getFlag(FLAG_C)) a -= 0x60;
                if (getFlag(FLAG_H)) a -= 0x06;
            }
            setFlag(FLAG_Z, a == 0);
            setFlag(FLAG_H, false);
            return 4;
        }
        case 0xF3: ime = false; imePending = false; return 4; // DI
        case 0xFB: imePending = true; return 4; // EI
        case 0x76: halted = true; return 4; // HALT
        case 0x10: fetch8(); return 4; // STOP
        case 0xCB: { // CB
            return executeCB(fetch8());
        }
        default:
            printf("Unknown opcode %02X at %04X\n", op, pc - 1);
            exit(1);
    }
}

uint8_t CPU::getReg8(int i) {
    /*
       | 0  | 1  | 2  | 3  | 4  | 5  | 6  | 7  |
       |----+----+----+----+----+----+----+----|
       | B  | C  | D  | E  | H  | L  |(HL)| A  |
    */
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

bool CPU::condition(int cc) {
    switch (cc) {
        case 0: return !getFlag(FLAG_Z);
        case 1: return getFlag(FLAG_Z);
        case 2: return !getFlag(FLAG_C);
        default: return getFlag(FLAG_C);
    }
}

void CPU::push16(uint16_t v) {
    --sp; mmu.write(sp, v >> 8);    // high byte
    --sp; mmu.write(sp, v & 0xFF);  // low byte
}

uint16_t CPU::pop16() {
    uint8_t lo = mmu.read(sp); ++sp;
    uint8_t hi = mmu.read(sp); ++sp;
    return (hi << 8) | lo;
}

void CPU::alu(int op, uint8_t v) {
    switch (op) {
        case 0: { // ADD
            int r = a + v;
            setFlag(FLAG_Z, (r & 0xFF) == 0);
            setFlag(FLAG_N, false);
            setFlag(FLAG_H, ((a & 0xF) + (v & 0xF)) > 0xF);
            setFlag(FLAG_C, r > 0xFF);
            a = r & 0xFF;
            break;
        }
        case 1: { // ADC
            int carry = getFlag(FLAG_C) ? 1 : 0;
            int r = a + v + carry;
            setFlag(FLAG_Z, (r & 0xFF) == 0);
            setFlag(FLAG_N, false);
            setFlag(FLAG_H, ((a & 0xF) + (v & 0xF) + carry) > 0xF);
            setFlag(FLAG_C, r > 0xFF);
            a = r & 0xFF;
            break;
        }
        case 2: { // SUB
            int r = a - v;
            setFlag(FLAG_Z, (r & 0xFF) == 0);
            setFlag(FLAG_N, true);
            setFlag(FLAG_H, (a & 0xF) < (v & 0xF));
            setFlag(FLAG_C, a < v);
            a = r & 0xFF;
            break;
        }
        case 3: { // SBC
            int carry = getFlag(FLAG_C) ? 1 : 0;
            int r = a - v - carry;
            setFlag(FLAG_Z, (r & 0xFF) == 0);
            setFlag(FLAG_N, true);
            setFlag(FLAG_H, (a & 0xF) < (v & 0xF) + carry);
            setFlag(FLAG_C, a < v + carry);
            a = r & 0xFF;
            break;
        }
        case 4: { // AND
            a = a & v;
            setFlag(FLAG_Z, a == 0);
            setFlag(FLAG_N, false);
            setFlag(FLAG_H, true);
            setFlag(FLAG_C, false);
            break;
        }
        case 5: { // XOR
            a = a ^ v;
            setFlag(FLAG_Z, a == 0);
            setFlag(FLAG_N, false);
            setFlag(FLAG_H, false);
            setFlag(FLAG_C, false);
            break;
        }
        case 6: { // OR
            a = a | v;
            setFlag(FLAG_Z, a == 0);
            setFlag(FLAG_N, false);
            setFlag(FLAG_H, false);
            setFlag(FLAG_C, false);
            break;
        }
        case 7: { // CP
            int r = a - v;
            setFlag(FLAG_Z, (r & 0xFF) == 0);
            setFlag(FLAG_N, true);
            setFlag(FLAG_H, (a & 0xF) < (v & 0xF));
            setFlag(FLAG_C, a < v);
            break;
        }
    }
}

int CPU::executeCB(uint8_t op) {
    int x = op >> 6; // (0 = rotate/shift group, 1 = BIT, 2 = RES, 3 = SET)
    int y = (op >> 3) & 7; // Number to rotate/shift or bit number
    int z = op & 7; // Register
    uint8_t v = getReg8(z);

    int cycles = (z == 6) ? 16 : 8;

    switch (x) {
        case 0: { // rotate/switch
            switch (y) {
                case 0: {// RLC
                    uint8_t out = v >> 7;
                    uint8_t r = (v << 1) | out;
                    setFlag(FLAG_Z, r == 0);
                    setFlag(FLAG_N, false);
                    setFlag(FLAG_H, false);
                    setFlag(FLAG_C, out);
                    setReg8(z, r);
                    break;
                }
                case 1: { // RRC
                    uint8_t out = v & 1;
                    uint8_t r = (v >> 1) | (out << 7);
                    setFlag(FLAG_Z, r == 0);
                    setFlag(FLAG_N, false);
                    setFlag(FLAG_H, false);
                    setFlag(FLAG_C, out);
                    setReg8(z, r);
                    break;
                }
                case 2: { // RL
                    bool oldC = getFlag(FLAG_C);
                    uint8_t out = v >> 7;
                    uint8_t r = (v << 1) | oldC;
                    setFlag(FLAG_Z, r == 0);
                    setFlag(FLAG_N, false);
                    setFlag(FLAG_H, false);
                    setFlag(FLAG_C, out);
                    setReg8(z, r);
                    break;
                }
                case 3: { // RR
                    bool oldC = getFlag(FLAG_C);
                    uint8_t out = v & 1;
                    uint8_t r = (v >> 1) | (oldC << 7);
                    setFlag(FLAG_Z, r == 0);
                    setFlag(FLAG_N, false);
                    setFlag(FLAG_H, false);
                    setFlag(FLAG_C, out);
                    setReg8(z, r);
                    break;
                }
                case 4: { // SLA
                    uint8_t out = v >> 7;
                    uint8_t r = v << 1;
                    setFlag(FLAG_Z, r == 0);
                    setFlag(FLAG_N, false);
                    setFlag(FLAG_H, false);
                    setFlag(FLAG_C, out);
                    setReg8(z, r);
                    break;
                }
                case 5: { // SRA
                    uint8_t out = v & 1;
                    uint8_t r = (v & 0x80) | (v >> 1);
                    setFlag(FLAG_Z, r == 0);
                    setFlag(FLAG_N, false);
                    setFlag(FLAG_H, false);
                    setFlag(FLAG_C, out);
                    setReg8(z, r);
                    break;
                }
                case 6: { // SWAP
                    uint8_t r = (v << 4) | (v >> 4);
                    setFlag(FLAG_Z, r == 0);
                    setFlag(FLAG_N, false);
                    setFlag(FLAG_H, false);
                    setFlag(FLAG_C, false);
                    setReg8(z, r);
                    break;
                }
                case 7: { // SRL
                    uint8_t out = v & 1;
                    uint8_t r = v >> 1;
                    setFlag(FLAG_Z, r == 0);
                    setFlag(FLAG_N, false);
                    setFlag(FLAG_H, false);
                    setFlag(FLAG_C, out);
                    setReg8(z, r);
                    break;
                }
            }
            break;
        }
        case 1: { // BIT y, v
            setFlag(FLAG_Z, (v & (1 << y)) == 0);
            setFlag(FLAG_N, false);
            setFlag(FLAG_H, true);
            if (z == 6) cycles = 12;
            break;
        }
        case 2: { // RES y, v
            setReg8(z, v & ~(1 << y));
            break;
        }
        case 3: { // SET y, v
            setReg8(z, v | (1 << y));
            break;
        }
    }
    return cycles;
}

int CPU::handleInterrupts() {
    // IE & IF & 0x1F [ Joypad (4) / Serial (3) / Timer (2) / LCD (1) / VBlank (0) ]
    uint8_t pending = mmu.read(0xFFFF) & mmu.read(0xFF0F) & 0x1F;
    if (!ime || pending == 0) return 0;
    for (int bit = 0; bit < 5; ++bit) {
        if (pending & (1 << bit)) {
            ime = false;
            // Reset interrupt flag (IF)
            mmu.memory[0xFF0F] &= ~(1 << bit);
            push16(pc);
            pc = 0x40 + bit * 8;
            return 20;
        }
    }
    return 0;
}