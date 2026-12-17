#pragma once
#include "mmu.h"

struct Square {
    uint16_t base;
    bool on = false;
    int timer = 0, step = 0, volume = 0;
};

struct APU {
    MMU& mmu;
    std::vector<float> samples;
    int sample_counter = 0;

    Square ch1{0xFF10};
    Square ch2{0xFF15};

    APU(MMU& m) : mmu(m) {}

    void tick(int cycles);
    float mix();
    int squareTime(Square& ch);
    void triggerSquare(Square& ch);
    void stepSquare(Square& ch);
    int squareOutput(Square& ch);
};