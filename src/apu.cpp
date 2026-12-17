#include "apu.h"

const int DUTY[4][8] = {
    {0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,1,1},
    {0,1,1,1,1,1,1,0}
};

void APU::tick(int cycles) {
    if (mmu.apu_trigger[0]) { 
        triggerSquare(ch1);
        mmu.apu_trigger[0] = false;
    }
    if (mmu.apu_trigger[1]) { 
        triggerSquare(ch2);
        mmu.apu_trigger[1] = false;
    }
    for (int i = 0; i < cycles; ++i) {
        stepSquare(ch1);
        stepSquare(ch2);
    }
    frame_counter += cycles;
    if (frame_counter >= 8192) {
        frame_counter -= 8192;
        frameTick();
    }
    sample_counter += cycles * 44100;
    while (sample_counter >= 4194304) { 
        sample_counter -= 4194304; samples.push_back(mix());
    }
}

float APU::mix() {
    return (squareOutput(ch1) + squareOutput(ch2)) / 30.0f * 0.25f;
}

int APU::squareTime(Square& ch) {
    int period = ((mmu.memory[ch.base + 4] & 0x07) << 8) | mmu.memory[ch.base + 3];
    return (2048 - period) * 4;
}

void APU::triggerSquare(Square& ch) {
    ch.sweep_counter = 0;
    ch.env_counter = 0;
    ch.on = true;
    ch.timer = squareTime(ch);
    ch.volume = mmu.memory[ch.base + 2] >> 4;
    if ((mmu.memory[ch.base + 2] & 0xF8) == 0) ch.on = false;
    ch.length = 64 - (mmu.memory[ch.base + 1] & 0x3F);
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

void APU::frameTick() {
    if (frame_step % 2 == 0) {
        lengthTick(ch1);
        lengthTick(ch2);
        if (frame_step == 2 or frame_step == 6) sweepTick(ch1);
    }
    if (frame_step == 7) {
        envelopeTick(ch1);
        envelopeTick(ch2);
    } 
    frame_step = (frame_step + 1) % 8;
}

void APU::lengthTick(Square& ch) {
    if ((mmu.memory[ch.base + 4] & 0x40) and ch.length > 0) {
        --ch.length;
        if (ch.length == 0) ch.on = false;
    }
}

void APU::envelopeTick(Square& ch) {
    uint8_t nr2 = mmu.memory[ch.base + 2];
    int pace = nr2 & 0x07;
    if (pace == 0) return;          // no fading

    ++ch.env_counter;
    if (ch.env_counter >= pace) {
        ch.env_counter = 0;
        if (nr2 & 0x08) {
            if (ch.volume < 15) ++ch.volume;
        } else {
            if (ch.volume > 0) --ch.volume;
        }
    }
}

void APU::sweepTick(Square& ch) {
    uint8_t nr0 = mmu.memory[ch.base];
    int pace = (nr0 >> 4) & 0x07;
    int shift = nr0 & 0x07;
    if (pace == 0) return;

    ++ch.sweep_counter;
    if (ch.sweep_counter < pace) return;
    ch.sweep_counter = 0;

    int period = ((mmu.memory[ch.base + 4] & 0x07) << 8) | mmu.memory[ch.base + 3];
    int change = period >> shift;
    int new_period = (nr0 & 0x8) ? period - change : period + change;

    if (new_period > 2047) {
        ch.on = false;
    } else {
        if (shift > 0) {
            mmu.memory[ch.base + 3] = new_period & 0xFF;
            mmu.memory[ch.base + 4] = (mmu.memory[ch.base + 4] & 0xF8) | (new_period >> 8);
        }
    }
}

 int APU::waveOutput() {
    if (!ch3.on) return false;
    uint8_t byte = mmu.memory[0xFF30 + ch3.pos / 2];
    int value = byte & 0x0F;
    if (ch3.pos % 2 == 0) value = byte >> 4;
    return value; 
 }