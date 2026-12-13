#include <fstream>
#include <vector>
#include <iterator>
#include <cstdint>
#include <cstdio>
#include <string>
#include <SDL2/SDL.h>
#include "mmu.h"
#include "cpu.h"
#include "timer.h"
#include "ppu.h"
#include "joypad.h"

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);

    bool trace = false;

    if (argc < 2) {
        printf("Usage: gameboy-emulator <rom file>");
        return 1;
    } else if (argc > 2 and std::string(argv[2]) == "--trace") {
        trace = true;
    }

    std::ifstream file(argv[1], std::ios::binary);
    if (!file) { printf("Cannot open file\n"); return 1; }
    std::vector<uint8_t> data(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );

    MMU mmu = MMU();
    mmu.loadRom(data);

    Joypad joypad;
    mmu.joypad = &joypad;

    CPU cpu = CPU(mmu);
    cpu.reset();

    Timer timer = Timer(mmu);

    PPU ppu = PPU(mmu);

    SDL_Window* window = SDL_CreateWindow("Game Boy", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, 160 * 4, 144 * 4, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, 0);

    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
    SDL_TEXTUREACCESS_STREAMING, 160, 144);
    uint32_t pixels[160 * 144];

    const uint32_t COLORS[4] = { 0xFFFFFFFF, 0xFFAAAAAA, 0xFF555555, 0xFF000000 };

    bool running = true;
    while (running) {
        uint32_t start = SDL_GetTicks();
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) {
                bool pressed = (event.type == SDL_KEYDOWN);
                bool known = true;
                switch (event.key.keysym.sym) {
                    case SDLK_UP: joypad.up = pressed; break;
                    case SDLK_DOWN: joypad.down = pressed; break;
                    case SDLK_LEFT: joypad.left = pressed; break;
                    case SDLK_RIGHT: joypad.right = pressed; break;
                    case SDLK_z: joypad.a = pressed; break;
                    case SDLK_x: joypad.b = pressed; break;
                    case SDLK_RETURN: joypad.start = pressed; break;
                    case SDLK_BACKSPACE: joypad.select = pressed; break;
                    default: known = false; break;
                }
                if (pressed and known and event.key.repeat == 0) mmu.requestInterrupt(4);
            }
        }
        int frame_cycles = 0;
        while (frame_cycles < 70224) { // 456 dots per line × 154 lines (144 visible + 10 VBlank) = 70224
            if (trace) cpu.printState();
            int cycles = cpu.step();
            timer.tick(cycles);
            ppu.tick(cycles);
            frame_cycles += cycles;
        }

        for (int y = 0; y < 144; ++y) {
            for (int x = 0; x < 160; ++x) {
                pixels[y * 160 + x] = COLORS[ppu.frame_buffer[y * 160 + x]];
            }
        }
        SDL_UpdateTexture(texture, nullptr, pixels, 160 * 4);
        SDL_RenderCopy(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);
        uint32_t elapsed = SDL_GetTicks() - start;
        if (elapsed < 16) SDL_Delay(16 - elapsed);
    }
    SDL_Quit();
}