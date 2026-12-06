#pragma once
#include "mmu.h"

struct Timer {
    MMU& mmu;
    int div_counter = 0;
    int tima_counter = 0;

    const uint16_t DIV = 0xFF04;
    const uint16_t TIMA = 0xFF05;
    const uint16_t TMA = 0xFF06;
    const uint16_t TAC = 0xFF07;

    Timer(MMU& m) : mmu(m) {}
    void tick(int cycles);
};