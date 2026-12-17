cmake_minimum_required(VERSION 3.16)
project(gameboy-emulator CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/mmu.cpp
    src/cpu.cpp
    src/timer.cpp
    src/ppu.cpp
    src/joypad.cpp
    src/apu.cpp
)

find_package(SDL2 REQUIRED)

target_link_libraries(${PROJECT_NAME} PRIVATE SDL2::SDL2)

target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
