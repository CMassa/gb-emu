#pragma once
#include <cstdint>

struct Joypad {
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
    bool a = false;
    bool b = false;
    bool start = false;
    bool select = false;

    uint8_t read(uint8_t select_bits);
};