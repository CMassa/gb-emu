# Game Boy Emulator

A Game Boy (DMG) emulator written in plain C++17, built step by step as a learning project.

## Requirements

- **g++** (C++17 compiler): turns the C++ code into a program
- **CMake**: organizes the build
- **SDL2**: opens the window, draws pixels and reads the keyboard
- **git**: version control
- **Python 3**: runs gameboy-doctor, which checks the CPU trace log

## Build

```sh
cmake -S . -B build    # only needed again when CMakeLists.txt changes
cmake --build build
./build/gameboy-emulator
```

## Run

```sh
./build/gameboy-emulator path/to/rom.gb

# Run tetris
./build/gameboy-emulator roms/tetris.gb
```

![alt text](image.png)