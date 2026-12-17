#pragma once
#include "mmu.h"

struct Square {
    uint16_t base;
    bool on = false;
    int timer = 0, step = 0, volume = 0;
    int length = 0;
    int env_counter = 0;
    int sweep_counter = 0;
};

struct Wave {
    bool on = false;
    int timer = 0, pos = 0, length = 0;
};

struct APU {
    MMU& mmu;
    std::vector<float> samples;
    int sample_counter = 0;
    int frame_counter = 0;   // cycles since the last beat
    int frame_step = 0;      // which beat we're on (0-7)

    Square ch1{0xFF10};
    Square ch2{0xFF15};
    Wave ch3;

    APU(MMU& m) : mmu(m) {}

    void tick(int cycles);
    float mix();
    int squareTime(Square& ch);
    void triggerSquare(Square& ch);
    void stepSquare(Square& ch);
    int squareOutput(Square& ch);
    void frameTick();
    void lengthTick(Square& ch);
    void envelopeTick(Square& ch);
    void sweepTick(Square& ch);
    int waveOutput();
};