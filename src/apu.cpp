#include "apu.h"

const int DUTY[4][8] = {
    {0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,1,1},
    {0,1,1,1,1,1,1,0}
};

void APU::tick(int cycles) {
    if (mmu.apu_trigger[1]) { 
        triggerSquare(ch2);
        mmu.apu_trigger[1] = false;
    }
    for (int i = 0; i < cycles; ++i) stepSquare(ch2);
    sample_counter += cycles * 44100;
    while (sample_counter >= 4194304) { 
        sample_counter -= 4194304; samples.push_back(mix());
    }
}

float APU::mix() {
    return squareOutput(ch2) / 15.0f * 0.25f;
}

int APU::squareTime(Square& ch) {
    int period = ((mmu.memory[ch.base + 4] & 0x07) << 8) | mmu.memory[ch.base + 3];
    return (2048 - period) * 4;
}

void APU::triggerSquare(Square& ch) {
    ch.on = true;
    ch.timer = squareTime(ch);
    ch.volume = mmu.memory[ch.base + 2] >> 4;
    if ((mmu.memory[ch.base + 2] & 0xF8) == 0) ch.on = false;
}

void APU::stepSquare(Square& ch) {
    --ch.timer;
    if (ch.timer <= 0) {
        ch.timer = squareTime(ch);
        ch.step = (ch.step + 1) % 8;
    }
}

int APU::squareOutput(Square& ch) {
    if (!ch.on) return 0;
    int duty = mmu.memory[ch.base + 1] >> 6;
    if(DUTY[duty][ch.step] == 1) return ch.volume;
    return 0;
}