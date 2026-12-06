#include "timer.h"

void Timer::tick(int cycles) {
    div_counter += cycles;
    while (div_counter >= 256) {
        div_counter -= 256;
        ++mmu.memory[DIV];
    }

    uint8_t tac = mmu.memory[TAC];
    bool timer_on = (tac >> 2) & 1;
    int speed = 1024;
    if ((tac & 3) == 1) speed = 16;
    else if ((tac & 3) == 2) speed = 64;
    else if ((tac & 3) == 3) speed = 256;
    if (timer_on) {
        tima_counter += cycles;
        while (tima_counter >= speed) {
            tima_counter -= speed;
            ++mmu.memory[TIMA];
            if (mmu.memory[TIMA] == 0) {
                mmu.memory[TIMA] = mmu.memory[TMA];
                mmu.requestInterrupt(2);
            }
        }
    }
}