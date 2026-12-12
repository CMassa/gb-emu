#pragma once
#include <array>
#include <cstdlib>
#include <algorithm>
#include "mmu.h"

const int DOTS_PER_LINE = 456;
const int SCREEN_WIDTH = 160;
const int SCREEN_HEIGHT = 144; // Visible lines; VBlank starts at this LY
const int LINES_PER_FRAME = 154; // LY goes 0..153
const uint16_t LY = 0xFF44;
const uint16_t STAT = 0xFF41; // LCD status
const uint16_t LYC = 0xFF45;
const uint16_t LCDC = 0xFF40; // LCD control
const uint16_t SCX = 0xFF43;
const uint16_t SCY = 0xFF42;
const uint16_t BGP = 0xFF47;
const uint16_t WY = 0xFF4A;
const uint16_t WX = 0xFF4B;
const uint16_t OAM = 0xFE00;

struct PPU {
    MMU& mmu;
    int dots = 0; // cycles into the current line
    int frame_count = 0;
    std::array<uint8_t, SCREEN_WIDTH * SCREEN_HEIGHT> frame_buffer{};
    std::array<uint8_t, SCREEN_WIDTH> line_color{};
    int window_line = 0;

    PPU(MMU& m) : mmu(m) {}
    void tick(int cycles);
    int tilePixel(uint16_t addr, int x, int y);
    uint16_t tileAddress(uint8_t number);
    void renderLine(int ly);
};