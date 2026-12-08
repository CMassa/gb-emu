#include "ppu.h"

void PPU::tick(int cycles) {
    if (!(mmu.memory[LCDC] & 0x80)) {
        dots = 0;
        mmu.memory[LY] = 0;
        mmu.memory[STAT] &= 0xFC;
        return;
    }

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

    /* DEBUG
    if (frame_count == 60) {
        for (int tile = 0; tile < 64; ++tile) {
            uint16_t addr = 0x8000 + tile * 16;
            for (int y = 0; y < 8; ++y) {
                for (int x = 0; x < 8; ++x) {
                    int color = tilePixel(addr, x, y);
                    if (color == 0) printf(" ");
                    else if (color == 1) printf(".");
                    else if (color == 2) printf("+");
                    else printf("#");
                }
                printf("\n");
            }
        }
        exit(0);
    }
    */
}

int PPU::tilePixel(uint16_t addr, int x, int y) {
    // color number of pixel (x, y) in the tile stored in addr
    uint8_t lo = mmu.memory[addr + y * 2];
    uint8_t hi = mmu.memory[addr + y * 2 + 1];
    int bit = 7 - x;
    int color = (((hi >> bit) & 1) << 1) | ((lo >> bit) & 1);
    return color;
}

uint16_t PPU::tileAddress(uint8_t number) {
    if (mmu.memory[LCDC] & 0x10) {
        return 0x8000 + number * 16;
    } else {
        return 0x9000 + (int8_t) number * 16;
    }
}

void PPU::renderLine(int ly) {

}