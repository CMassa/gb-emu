#include "ppu.h"

void PPU::tick(int cycles) {
    dots += cycles;
    if (dots >= DOTS_PER_LINE) {
        dots -= DOTS_PER_LINE;
        uint8_t ly = mmu.memory[LY] + 1;
        if (ly >= LINES_PER_FRAME) ly = 0;
        mmu.memory[LY] = ly;
        if (ly == mmu.memory[LYC]) {
            mmu.memory[STAT] |= 0x04;
            if (mmu.memory[STAT] & 0x40) mmu.requestInterrupt(1);
        } else {
            mmu.memory[STAT] &= ~0x04;
        }
        if (ly == SCREEN_HEIGHT) {
            mmu.requestInterrupt(0);
            frame_count++;
        }
    }

    int old_mode = mmu.memory[STAT] & 0x03;
    int mode;
    if (mmu.memory[LY] >= SCREEN_HEIGHT) mode = 1;
    else if (dots < 80) mode = 2;
    else if (dots < 252) mode = 3;
    else mode = 0;

    mmu.memory[STAT] = (mmu.memory[STAT] & 0xFC) | mode;

    if (old_mode != mode) {
        if ((mode == 0 && (mmu.memory[STAT] & 0x08)) || 
            (mode == 1 && (mmu.memory[STAT] & 0x10)) ||
            (mode == 2 && (mmu.memory[STAT] & 0x20))
        ) {
            mmu.requestInterrupt(1);
        }
    }
}