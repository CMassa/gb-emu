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
            window_line = 0;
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
        if (mode == 0) renderLine(mmu.memory[LY]);
        if ((mode == 0 and (mmu.memory[STAT] & 0x08)) || 
            (mode == 1 and (mmu.memory[STAT] & 0x10)) ||
            (mode == 2 and (mmu.memory[STAT] & 0x20))
        ) {
            mmu.requestInterrupt(1);
        }
    }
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
    uint8_t lcdc = mmu.memory[LCDC];

    // Draw map
    uint16_t map = lcdc & 0x08 ? 0x9C00 : 0x9800;
    for (int x = 0; x < SCREEN_WIDTH; ++x) {
        int color = 0;
        if (lcdc & 0x01) {
            int bgX = (x + mmu.memory[SCX]) & 255;
            int bgY = (ly + mmu.memory[SCY]) & 255;
            int number = mmu.memory[map + (bgY / 8) * 32 + (bgX / 8)];
            color = tilePixel(tileAddress(number), bgX % 8, bgY % 8);
        }
        line_color[x] = color;
        frame_buffer[ly * SCREEN_WIDTH + x] = (mmu.memory[BGP] >> (color * 2)) & 3;
    }

    // Draw window
    uint16_t window = lcdc & 0x40 ? 0x9C00 : 0x9800;
    int wx = mmu.memory[WX] - 7; // Hardware quirk
    if (lcdc & 0x01 and lcdc & 0x20 and ly >= mmu.memory[WY] and wx < 160) {
        for (int x = 0; x < 160; ++x) {
            int color = 0;
            if (x >= wx) {
                int winX = x - wx;
                int winY = window_line;
                int number = mmu.memory[window + (winY / 8) * 32 + (winX / 8)];
                color = tilePixel(tileAddress(number), winX % 8, winY % 8);
                line_color[x] = color;
                frame_buffer[ly * SCREEN_WIDTH + x] = (mmu.memory[BGP] >> (color * 2)) & 3;
            }
        }
        ++window_line;
    }

    // Draw sprites
    if (lcdc & 0x02) {
        int height = lcdc & 0x04 ? 16 : 8;
        int sprites[10];
        int count = 0;
        for (int i = 0; i < 40; ++i) {
            int y = mmu.memory[OAM + i * 4];
            if (ly >= y - 16 and ly < y - 16 + height) {
                sprites[count] = i;
                ++count;
                if (count == 10) break;
            }
        }
        // Sort sprites by X (if overlapping, smaller wins)
        std::stable_sort(sprites, sprites + count, [this](int a, int b) {
            return mmu.memory[OAM + a * 4 + 1] < mmu.memory[OAM + b * 4 +1];
        });
        bool taken[160] = {};
        for (int i = 0; i < count; ++i) {
            int s = sprites[i];
            int y = mmu.memory[OAM + s * 4];
            int x = mmu.memory[OAM + s * 4 + 1];
            int tile_number = mmu.memory[OAM + s * 4 + 2];
            if (height == 16) tile_number &= 0xFE;
            int flags = mmu.memory[OAM + s * 4 + 3];
            int row = ly - (y - 16);
            if (flags & 0x40) row = height - 1 - row;
            for (int px = 0; px < 8; ++px) {
                int col = px;
                if (flags & 0x20) col = 7 - col;
                int color = tilePixel(0x8000 + tile_number * 16, col, row);
                int screen_x = x - 8 + px;
                if ((screen_x >= 0 and screen_x < 160) and color != 0 and !taken[screen_x]) {
                    taken[screen_x] = true;
                    if (!(flags & 0x80) or line_color[screen_x] == 0) {
                        int palette = (flags & 0x10) ? mmu.memory[0xFF49] : mmu.memory[0xFF48];
                        frame_buffer[ly * SCREEN_WIDTH + screen_x] = (palette >> (color * 2)) & 3;
                    }
                }
            }
        }
    }
}