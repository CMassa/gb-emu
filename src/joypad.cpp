#include "joypad.h"

uint8_t Joypad::read(uint8_t select_bits) {
    int nibble = 0x0F;
    if (!(select_bits & 0x10)) { // D-pad
        if (right) nibble &= ~0x01;
        if (left) nibble &= ~0x02;
        if (up) nibble &= ~0x04;
        if (down) nibble &= ~0x08;
    }
    if (!(select_bits & 0x20)) { // buttons
        if (a) nibble &= ~0x01;
        if (b) nibble &= ~0x02;
        if (select) nibble &= ~0x04;
        if (start) nibble &= ~0x08;
    }
    return 0xC0 | select_bits | nibble;
}