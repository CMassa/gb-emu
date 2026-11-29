#include "mmu.h"

uint8_t MMU::read(uint16_t addr) {
    return memory[addr];
}

void MMU::write(uint16_t addr, uint8_t value) {
    memory[addr] = value;
}

void MMU::loadRom(const std::vector<uint8_t>& data) {
    
}