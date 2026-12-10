#include <fstream>
#include <vector>
#include <iterator>
#include <cstdint>
#include <cstdio>
#include <SDL2/SDL.h>
#include "mmu.h"
#include "cpu.h"
#include "timer.h"
#include "ppu.h"

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);

    bool trace = false;

    if (argc < 2) {
        printf("Usage: gameboy-emulator <rom file>");
        return 1;
    } else if (argc > 2 and std::string(argv[2]) == "--trace") {
        trace = true;
    }
    //printf("Running %s\n", argv[1]);

    std::ifstream file(argv[1], std::ios::binary);
    if (!file) { printf("Cannot open file\n"); return 1; }
    std::vector<uint8_t> data(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );
    /*printf("Size: %zu bytes\n", data.size());
    printf("ROM Name: ");
    for(uint16_t address = 0x0134; address <= 0x0143; ++address) {
        if (data[address] == 0x00) break;
        printf("%c", data[address]);
    }
    printf("\n");
    printf("Cartridge type: 0x%02x\n", data[0x147]);
    printf("ROM size: %d\n", 32768 << data[0x148]);*/

    MMU mmu = MMU();
    mmu.loadRom(data);

    CPU cpu = CPU(mmu);
    cpu.reset();

    Timer timer = Timer(mmu);

    PPU ppu = PPU(mmu);

    uint64_t total_cycles = 0;
    while (true) {
        if (trace) cpu.printState();
        int cycles = cpu.step();
        timer.tick(cycles);
        ppu.tick(cycles);
        total_cycles += cycles;
    }
    SDL_Quit();
}