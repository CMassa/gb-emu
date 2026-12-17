#pragma once
#include <cstdint>
#include <array>
#include <vector>
#include <cstdio>
#include <ctime>
#include "joypad.h"

/*
| Addresses   | Name          | Description                              |
|-------------|---------------|------------------------------------------|
| 0000–3FFF   | ROM bank 0    | First 16 KB of the cartridge             |
| 4000–7FFF   | ROM bank N    | Next 16 KB of the cartridge (switchable) |
| 8000–9FFF   | VRAM          | Video RAM: graphics tiles and maps       |
| A000–BFFF   | External RAM  | RAM inside the cartridge (save games)    |
| C000–DFFF   | WRAM          | Work RAM: the console's main RAM         |
| E000–FDFF   | Echo RAM      | A mirror (copy) of `C000–DDFF`           |
| FE00–FE9F   | OAM           | Sprite information                       |
| FEA0–FEFF   | Unusable      | Nothing here                             |
| FF00–FF7F   | I/O registers | Buttons, timer, screen control...        |
| FF80–FFFE   | HRAM          | Small fast RAM                           |
| FFFF        | IE            | Interrupt Enable register                |
*/
struct MMU {
    std::array<uint8_t, 0x10000> memory{};
    std::vector<uint8_t> rom;
    std::vector<uint8_t> ram;
    std::vector<uint8_t> boot;
    bool boot_active = false;

    Joypad* joypad = nullptr;
    int rom_bank_low = 1;
    int bank2 = 0;
    int mode = 0; // 0: bank2 for ROM, RAM uses bank 0 / 1: bank2 picks RAM bank
    int ram_bank = 0;
    int rom_bank_high = 0; // MBC5 support
    uint8_t cartridge_type = 0;
    bool ram_enabled = false;
    int mbc = 0;
    bool battery = false;

    int rtc[5] = {};
    long long rtc_start = 0;
    int last_latch = 0xFF;

    bool apu_trigger[4] = {};

    uint8_t read(uint16_t addr);
    void write(uint16_t addr, uint8_t value);
    void loadRom(const std::vector<uint8_t>& data);
    void requestInterrupt(int bit);
};