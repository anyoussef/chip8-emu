#include "chip8.hpp"
#include <iomanip>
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

  for (int i = 0; i < 10; ++i) {
    std::uint16_t opcode = chip8.fetch();
    std::cout << std::hex << std::uppercase << std::setfill('0') << std::setw(4)
              << opcode << '\n';
  }

  return 0;
}
