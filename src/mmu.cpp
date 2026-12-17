#include "mmu.h"

uint8_t MMU::read(uint16_t addr) {
    if (boot_active and addr < 0x100) return  boot[addr];
    if (addr <= 0x3FFF) return rom[addr]; // ROM read
    if (addr >= 0xA000 and addr <= 0xBFFF) { // RAM read
        if (mbc == 3 and ram_bank > 3) {
            if (ram_enabled and ram_bank >= 0x08 and ram_bank <= 0x0C) return rtc[ram_bank - 0x08];
            return 0xFF;
        }
        if (ram_enabled and !ram.empty()) {
            int index = mode == 1 ? bank2 * 0x2000 + (addr - 0xA000) : addr - 0xA000;
            if (mbc == 3 or mbc == 5) index = ram_bank * 0x2000 + (addr - 0xA000);
            return ram[index % ram.size()];
        }
        else return 0xFF;
    }
    if (addr >= 0x4000 and addr <= 0x7FFF) { // ROM bank read
        int bank = (bank2 << 5) | rom_bank_low;
        if (mbc == 5) bank = (rom_bank_high << 8) | rom_bank_low;
        return rom[((bank * 0x4000 + (addr - 0x4000)) % rom.size())]; 
    }
    if (addr == 0xFF0F) return memory[addr] | 0xE0; // IF
    if (addr >= 0xE000 and addr <= 0xFDFF) addr -= 0x2000; // Align to WRAM space
    if (addr >= 0xFEA0 and addr <= 0xFEFF) return 0xFF; // Unusable area returns FF
    if (addr == 0xFF00) return joypad->read(memory[addr] & 0x30); // Joypad
    return memory[addr];
}

void MMU::write(uint16_t addr, uint8_t value) {
    if (addr == 0xFF50 and value != 0) boot_active = false;
    if (addr == 0xFF44) return;
    if (addr == 0xFF41) {
        memory[0xFF41] = (value & 0x78) | (memory[0xFF41] & 0x07);
        return;
    }
    if (addr == 0xFF04) {
        memory[0xFF04] = 0;
        return;
    }
    if (addr == 0xFF02 and value == 0x81) {
        fprintf(stderr, "%c", memory[0xFF01]);
    }
    if (addr == 0xFF46) { // OAM DMA: copy XX00–XX9F to FE00–FE9F
        for (int i = 0; i < 0xA0; ++i) {
            memory[0xFE00 + i] = read((value << 8) + i);
        }
    }
    if (addr == 0xFF00) {
        memory[0xFF00] = value & 0x30;
        return;
    }
    if (addr >= 0x2000 and addr <=0x3FFF) {
        if (mbc == 1) {
            rom_bank_low = value & 0x1F;
            if (rom_bank_low == 0) rom_bank_low = 1;
        } else if (mbc == 3) {
            rom_bank_low = value & 0x7F;
            if (rom_bank_low == 0) rom_bank_low = 1;
        } else if (mbc == 5) {
            if (addr <= 0x2FFF) { // low 8 bits
                rom_bank_low = value;
            } else {
                rom_bank_high = value & 1;
            }
        }
        return;
    }
    if (addr >= 0x4000 and addr <= 0x5FFF) {
        if (mbc == 1) bank2 = value & 3;
        else if (mbc == 3) ram_bank = value;
        else if (mbc == 5) ram_bank = value & 0x0F;
        return;
    }
    if (addr >= 0x6000 and addr <= 0x7FFF) {
        if (mbc == 1) mode = value & 1;
        if (last_latch == 0x00 and value == 0x01) {
            long long t = std::time(nullptr) - rtc_start;
            long days = t / 86400;
            rtc[0] = t % 60;
            rtc[1] = (t / 60) % 60;
            rtc[2] = (t / 3600) % 24;
            rtc[3] = days & 0xFF;
            rtc[4] = (days >> 8) & 1;
        }
        last_latch = value;
        return;
    }
    if (addr <= 0x1FFF) {
        if (mbc == 1 or mbc == 3 or mbc == 5) ram_enabled = (value & 0x0F) == 0x0A;
        return;
    }
    if (addr >= 0xA000 and addr <= 0xBFFF) { // RAM write
        if (mbc == 3 and ram_bank > 3) {
            if (ram_enabled and ram_bank >= 0x08 and ram_bank <= 0x0C) {
                rtc[ram_bank - 0x08] = value;
                long long days = rtc[3] + (rtc[4] & 1) * 256;
                rtc_start = std::time(nullptr) - (rtc[0] + rtc[1] * 60 + rtc[2] * 3600 + days * 86400);
            }
            return;
        }
        if (ram_enabled and !ram.empty()) {
            int index = mode == 1 ? bank2 * 0x2000 + (addr - 0xA000) : addr - 0xA000;
            if (mbc == 3 or mbc == 5) index = ram_bank * 0x2000 + (addr - 0xA000);
            ram[index % ram.size()] = value;
        }
        return;
    }
    if (addr < 0x8000) return; // Do not write ROM
    if (addr >= 0xE000 and addr <= 0xFDFF) addr -= 0x2000; // Align to WRAM space
    if (addr >= 0xFEA0 and addr <= 0xFEFF) return; // Ignore unusable area write
    if (value & 0x80) {
        if (addr == 0xFF14) apu_trigger[0] = true;
        if (addr == 0xFF19) apu_trigger[1] = true;
        if (addr == 0xFF1E) apu_trigger[2] = true;
        if (addr == 0xFF23) apu_trigger[3] = true;
    }
    memory[addr] = value;
}

void MMU::loadRom(const std::vector<uint8_t>& data) {
    rom = data;
    rtc_start = std::time(nullptr);
    uint16_t bytes_to_copy = 0x8000;
    if (data.size() < 0x8000) bytes_to_copy = data.size();
    for (uint16_t addr = 0x0000; addr < bytes_to_copy; ++addr) {
        memory[addr] = data[addr];
    }
    cartridge_type = data[0x0147];
    if (cartridge_type >= 0x01 and cartridge_type <= 0x03) { // MBC1
        mbc = 1;
        battery = cartridge_type == 0x03;
    } else if (cartridge_type >= 0x0F and cartridge_type <= 0x13) { // MBC3
        mbc = 3;
        battery = cartridge_type == 0x0F or cartridge_type == 0x10 or cartridge_type == 0x13;
    } else if (cartridge_type >= 0x19 and cartridge_type <= 0x1E) { // MBC5
        mbc = 5;
        battery = cartridge_type == 0x1B or cartridge_type == 0x1E;
    }
    uint8_t ram_size = data[0x0149];
    switch (ram_size) {
        case 0x00: ram.clear(); break;
        case 0x02: ram.resize(0x2000); break;   // 8KB
        case 0x03: ram.resize(0x8000); break;   // 32KB
        case 0x04: ram.resize(0x20000); break;  // 128KB
        case 0x05: ram.resize(0x10000); break;  // 64KB
        default: ram.clear(); break;
    }
}

void MMU::requestInterrupt(int bit) {
    memory[0xFF0F] |= (1 << bit);
}