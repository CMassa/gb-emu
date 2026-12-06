#include "timer.h"

void Timer::tick(int cycles) {
    div_counter += cycles;
    while (div_counter >= 256) {
        div_counter -= 256;
        mmu.memory[0xFF04]++;
    }
}