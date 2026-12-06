#pragma once
#include "mmu.h"

struct Timer {
    MMU& mmu;
    int div_counter = 0;
    int tima_counter = 0;

    Timer(MMU& m) : mmu(m) {}
    void tick(int cycles);
};