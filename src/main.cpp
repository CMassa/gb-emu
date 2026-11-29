#include <fstream>
#include <vector>
#include <iterator>
#include <cstdint>
#include <cstdio>
#include "mmu.h"

int main(int argc, char* argv[]) {

    if (argc < 2) {
        printf("Usage: gameboy-emulator <rom file>");
        return 1;
    }
    printf("Running %s", argv[1]);

    std::ifstream file(argv[1], std::ios::binary);
    if (!file) { printf("Cannot open file\n"); return 1; }
    std::vector<uint8_t> data(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );
    printf("Size: %zu bytes\n", data.size());
    printf("ROM Name: ");
    for(uint16_t address = 0x0134; address <= 0x0143; ++address) {
        if (data[address] == 0x00) break;
        printf("%c", data[address]);
    }
    printf("\n");

    printf("Cartridge type: 0x%02x\n", data[0x147]);
    printf("ROM size: %d\n", 32768 << data[0x148]);
    printf("Entrypoint: %02x %02x %02x %02x\n", data[0x0100], data[0x0101], data[0x0102], data[0x0103]);

    MMU mmu = MMU();
    mmu.write(0xC000, 0x42);
    printf("%02x\n", mmu.read(0xC000));

    return 0;
}