#include "ppu.h"

void PPU::tick(int cycles) {
    dots += cycles;
    if (dots >= DOTS_PER_LINE) {
        dots -= DOTS_PER_LINE;
        uint8_t ly = mmu.memory[LY] + 1;
        if (ly >= LINES_PER_FRAME) ly = 0;
        mmu.memory[LY] = ly;
        if (ly == SCREEN_HEIGHT) {
            mmu.requestInterrupt(0);
            frame_count++;
        }
    }
}