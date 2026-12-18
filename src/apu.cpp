#include "apu.h"

const int DUTY[4][8] = {
    {0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,1,1},
    {0,1,1,1,1,1,1,0}
};

const int WAVE_SHIFT[4] = {4, 0, 1, 2};

const int NOISE_DIVISOR[8] = {8, 16, 32, 48, 64, 80, 96, 112};

void APU::tick(int cycles) {
    if (mmu.apu_trigger[0]) { 
        triggerSquare(ch1);
        mmu.apu_trigger[0] = false;
    }
    if (mmu.apu_trigger[1]) { 
        triggerSquare(ch2);
        mmu.apu_trigger[1] = false;
    }
    if (mmu.apu_trigger[2]) { 
        triggerWave();
        mmu.apu_trigger[2] = false;
    }
    if (mmu.apu_trigger[3]) { 
        triggerNoise();
        mmu.apu_trigger[3] = false;
    }
    for (int i = 0; i < cycles; ++i) {
        stepSquare(ch1);
        stepSquare(ch2);
        stepWave();
        stepNoise();
    }
    frame_counter += cycles;
    if (frame_counter >= 8192) {
        frame_counter -= 8192;
        frameTick();
    }
    sample_counter += cycles * 44100;
    while (sample_counter >= 4194304) { 
        sample_counter -= 4194304; 
        samples.push_back(mix(true));    // left
        samples.push_back(mix(false));   // right
    }
}

float APU::mix(bool left) {
    if (!(mmu.memory[0xFF26] & 0x80)) return 0.0f;
    uint8_t nr51 = mmu.memory[0xFF25];
    int sum = 0;
    if (nr51 & (left ? 0x10 : 0x01)) sum += squareOutput(ch1);
    if (nr51 & (left ? 0x20 : 0x02)) sum += squareOutput(ch2);
    if (nr51 & (left ? 0x40 : 0x04)) sum += waveOutput();
    if (nr51 & (left ? 0x80 : 0x08)) sum += noiseOutput();
    float volume = (left ? (mmu.memory[0xFF24] >> 4) : mmu.memory[0xFF24]) & 0x07;
    volume = (volume + 1) / 8.0f;
    return sum / 60.0f * 0.25f * volume;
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
        waveLengthTick();
        lengthTick(ch4);
        if (frame_step == 2 or frame_step == 6) sweepTick(ch1);
    }
    if (frame_step == 7) {
        envelopeTick(ch1);
        envelopeTick(ch2);
        envelopeTick(ch4);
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
    if (!ch3.on) return 0;
    uint8_t byte = mmu.memory[0xFF30 + ch3.pos / 2];
    int value = byte & 0x0F;
    if (ch3.pos % 2 == 0) value = byte >> 4;
    int setting = (mmu.memory[0xFF1C] >> 5) & 0x03;
    return value >> WAVE_SHIFT[setting];
 }

int APU::waveTime() {
    int period = ((mmu.memory[0xFF1E] & 0x07) << 8) | mmu.memory[0xFF1D];
    return (2048 - period) * 2;
}

void APU::triggerWave() {
    ch3.on = (mmu.memory[0xFF1A] & 0x80) != 0;
    ch3.timer = waveTime();
    ch3.pos = 0;
    ch3.length = 256 - mmu.memory[0xFF1B];
}

void APU::stepWave() {
    --ch3.timer;
    if (ch3.timer <= 0) {
        ch3.timer = waveTime();
        ch3.pos = (ch3.pos + 1) % 32;
    }
}

void APU::waveLengthTick() {
    if ((mmu.memory[0xFF1E] & 0x40) and ch3.length > 0) {
        --ch3.length;
        if (ch3.length == 0) ch3.on = false;
    }
}

void APU::triggerNoise() {
    ch4.env_counter = 0;
    ch4.on = true;
    ch4.volume = mmu.memory[ch4.base + 2] >> 4;
    ch4.timer = noiseTime();
    ch4.lfsr = 0x7FFF;
    if ((mmu.memory[0xFF21] & 0xF8) == 0) ch4.on = false;
    ch4.length = 64 - (mmu.memory[ch4.base + 1] & 0x3F);
}

int APU::noiseTime() {
    int code = mmu.memory[0xFF22] & 0x07;
    int shift = mmu.memory[0xFF22] >> 4;
    return NOISE_DIVISOR[code] << shift;
}

void APU::stepNoise() {
    --ch4.timer;
    if (ch4.timer <= 0) {
        ch4.timer = noiseTime();
        int x = (ch4.lfsr & 1) ^ ((ch4.lfsr >> 1) & 1);
        ch4.lfsr = (ch4.lfsr >> 1) | (x << 14);
        if (mmu.memory[0xFF22] & 0x08) ch4.lfsr = (ch4.lfsr & ~(1 << 6)) | (x << 6);
    }
}

int APU::noiseOutput() {
    if (!ch4.on) return 0;
    return (ch4.lfsr & 1) ? 0 : ch4.volume;
}