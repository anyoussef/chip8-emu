#include "chip8.hpp"
#include <SDL3/SDL.h>
#include <iostream>

int main(int argc, char *argv[]) {

  SDL_Log("SDL version: %d", SDL_GetVersion());

  if (argc < 2) {
    std::cerr << "Not enough arguments" << "\n";
    return 1;
  }

  Chip8 chip8;

  bool rom_status = chip8.load_rom(argv[1]);

  if (!rom_status) {
    std::cerr << "Rom loading failed" << "\n";
    return 1;
  }

  constexpr int cycles_per_tick = 11;
  constexpr int total_ticks = 5000; // about 83 seconds of emulated time

  for (int tick = 0; tick < total_ticks; ++tick) {
    for (int i = 0; i < cycles_per_tick; ++i) {
      chip8.cycle();
    }
    chip8.tick_timers();
  }

  for (size_t row = 0; row < Chip8::screen_height; ++row) {
    for (size_t col = 0; col < Chip8::screen_width; ++col) {
      std::cout << (chip8.pixel(col, row) ? "\u2588" : " ");
    }
    std::cout << '\n';
  }

  return 0;
}
