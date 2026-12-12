#include "mmu.h"

uint8_t MMU::read(uint16_t addr) {
    if (addr == 0xFF0F) return memory[addr] | 0xE0; // IF
    if (addr >= 0xE000 && addr <= 0xFDFF) addr -= 0x2000; // Align to WRAM space
    if (addr >= 0xFEA0 && addr <= 0xFEFF) return 0xFF; // Unusable area returns FF
    if (addr == 0xFF00) return joypad->read(memory[addr] & 0x30); // Joypad
    return memory[addr];
}

void MMU::write(uint16_t addr, uint8_t value) {
    if (addr == 0xFF44) return;
    if (addr == 0xFF41) {
        memory[0xFF41] = (value & 0x78) | (memory[0xFF41] & 0x07);
        return;
    }
    if (addr == 0xFF04) {
        memory[0xFF04] = 0;
        return;
    }
    if (addr == 0xFF02 && value == 0x81) {
        fprintf(stderr, "%c", memory[0xFF01]);
    }
    if (addr == 0xFF46) { // OAM DMA: copy XX00–XX9F to FE00–FE9F
        for (int i = 0; i < 0xA0; ++i) {
            memory[0xFE00 + i] = read((value << 8) + i);
        }
    }
    if (addr == 0xFF00) {
        memory[0xFF00] = value & 0x30;
        return;
    }
    if (addr < 0x8000) return; // Do not write ROM
    if (addr >= 0xE000 && addr <= 0xFDFF) addr -= 0x2000; // Align to WRAM space
    if (addr >= 0xFEA0 && addr <= 0xFEFF) return; // Ignore unusable area write
    memory[addr] = value;
}

void MMU::loadRom(const std::vector<uint8_t>& data) {
    rom = data;
    uint16_t bytes_to_copy = 0x8000;
    if (data.size() < 0x8000) bytes_to_copy = data.size();
    for (uint16_t addr = 0x0000; addr < bytes_to_copy; ++addr) {
        memory[addr] = data[addr];
    }
}

void MMU::requestInterrupt(int bit) {
    memory[0xFF0F] |= (1 << bit);
}