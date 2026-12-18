#include "chip8.hpp"
#include <iostream>

int main(int argc, char *argv[]) {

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

  for (int i = 0; i < 50; ++i) {
    chip8.cycle();
  }

  for (size_t row = 0; row < Chip8::screen_height; ++row) {
    for (size_t col = 0; col < Chip8::screen_width; ++col) {
      std::cout << (chip8.pixel(col, row) ? "\u2588" : " ");
    }
    std::cout << '\n';
  }

  return 0;
}
