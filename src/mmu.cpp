#include "mmu.h"

uint8_t MMU::read(uint16_t addr) {
    return memory[addr];
}

void MMU::write(uint16_t addr, uint8_t value) {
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