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
#include "apu.h"

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);

    SDL_AudioSpec want{};
    want.freq = 44100;
    want.format = AUDIO_F32SYS;   // float samples
    want.channels = 2;            // stereo
    want.samples = 1024;
    SDL_AudioDeviceID audio = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
    SDL_PauseAudioDevice(audio, 0);   // 0 = start playing

    bool trace = false;
    bool paused = false;
    bool fast = false;
    int palette = 0;
    std::string boot_path = "";

    if (argc < 2) {
        printf("Usage: gameboy-emulator <rom file>");
        return 1;
    } else if (argc > 2) {
        for (int i = 2; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--trace") trace = true;
            if (arg == "--boot" and i + 1 < argc) boot_path = argv[i + 1];
        }
    }

    std::string path = std::string(argv[1]);

    std::ifstream rom_file(path, std::ios::binary);
    if (!rom_file) { printf("Cannot open file\n"); return 1; }
    std::vector<uint8_t> data(
        (std::istreambuf_iterator<char>(rom_file)),
        std::istreambuf_iterator<char>()
    );

    MMU mmu = MMU();
    mmu.loadRom(data);
    if (!boot_path.empty()) {
        std::ifstream boot_file(boot_path, std::ios::binary);
        if (!boot_file) printf("No existing save file!\n");
        else {
            std::vector<uint8_t> boot_data(
                (std::istreambuf_iterator<char>(boot_file)),
                std::istreambuf_iterator<char>()
            );
            if (boot_data.size() == 256) {
                mmu.boot_active = true;
                mmu.boot = boot_data;
            }
            else printf("No BOOT file found or correct!");
        }
    }

    size_t pos = path.find_last_of('.');
    std::string save_file_name = path.substr(0, pos) + ".sav";
    if (mmu.battery) {
        std::ifstream save_file(save_file_name, std::ios::binary);
        if (!save_file) printf("No existing save file!\n");
        else {
            std::vector<uint8_t> save_data(
                (std::istreambuf_iterator<char>(save_file)),
                std::istreambuf_iterator<char>()
            );
            if (save_data.size() == mmu.ram.size()) mmu.ram = save_data;
        }
    }

    Joypad joypad;
    mmu.joypad = &joypad;

    CPU cpu = CPU(mmu);
    if (!mmu.boot_active) cpu.reset();

    Timer timer = Timer(mmu);

    PPU ppu = PPU(mmu);

    APU apu = APU(mmu);

    SDL_Window* window = SDL_CreateWindow("Game Boy", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, 160 * 4, 144 * 4, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, 0);

    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
    SDL_TEXTUREACCESS_STREAMING, 160, 144);
    uint32_t pixels[160 * 144];

    const uint32_t PALETTES[2][4] = {
        { 0xFFFFFFFF, 0xFFAAAAAA, 0xFF555555, 0xFF000000 },
        { 0xFF9BBC0F, 0xFF8BAC0F, 0xFF306230, 0xFF0F380F }
    };

    bool running = true;
    while (running) {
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
                if (pressed and event.key.keysym.sym == SDLK_p and event.key.repeat == 0) paused = !paused;
                if (pressed and event.key.keysym.sym == SDLK_c and event.key.repeat == 0) palette = (palette + 1) % 2;
                if (event.key.keysym.sym == SDLK_SPACE) fast = pressed;
                /* DEBUG */
                if (pressed and event.key.keysym.sym == SDLK_d and event.key.repeat == 0) { 
                    paused = true; 
                    cpu.printState(); 
                }
                if (pressed and event.key.keysym.sym == SDLK_n) { 
                    if (paused) {
                        int cycles = cpu.step();
                        timer.tick(cycles);
                        ppu.tick(cycles);
                        apu.tick(cycles);
                        cpu.printState();
                    }
                }
            }
        }
        int frame_cycles = 0;
        if (!paused) {
            while (frame_cycles < 70224) { // 456 dots per line × 154 lines (144 visible + 10 VBlank) = 70224
                    if (trace) cpu.printState();
                    int cycles = cpu.step();
                    timer.tick(cycles);
                    ppu.tick(cycles);
                    apu.tick(cycles);
                    frame_cycles += cycles;
            }
        }

        for (int y = 0; y < 144; ++y) {
            for (int x = 0; x < 160; ++x) {
                pixels[y * 160 + x] = PALETTES[palette][ppu.frame_buffer[y * 160 + x]];
            }
        }
        SDL_UpdateTexture(texture, nullptr, pixels, 160 * 4);
        SDL_RenderCopy(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);
        if (!fast) {
            while (SDL_GetQueuedAudioSize(audio) > 6000 * sizeof(float)) SDL_Delay(1);
            SDL_QueueAudio(audio, apu.samples.data(), apu.samples.size() * sizeof(float));
        }
        apu.samples.clear();
        if (paused) SDL_Delay(16);
    }

    if (mmu.battery) {
        std::ofstream out(save_file_name, std::ios::binary);
        out.write((const char*) mmu.ram.data(), mmu.ram.size());
    }
    SDL_CloseAudioDevice(audio);
    SDL_Quit();
}