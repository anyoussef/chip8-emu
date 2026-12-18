#include "chip8.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>

static constexpr std::array<std::uint8_t, 80> font{
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};

Chip8::Chip8() {
  std::copy(font.begin(), font.end(), memory.begin() + font_start);
}

bool Chip8::load_rom(const std::filesystem::path &path) {

  // std::ios::binary means read raw bytes rb equivalent
  // means "start at the end of the file". That lets us ask for the file's size
  // in the next step
  std::ifstream file(path, std::ios::binary | std::ios::ate);

  if (!file)
    return false;

  std::streamsize size = file.tellg();
  if (size > mem_size - program_start)
    return false;

  // Return to start of file
  file.seekg(0, std::ios::beg);
  file.read(reinterpret_cast<char *>(&memory[program_start]), size);

  if (!file)
    return false;

  return true;
}

// Fetch the next instruction's opcodes
std::uint16_t Chip8::fetch() {

  std::uint8_t high = memory.at(pc);
  std::uint8_t low = memory.at(pc + 1);

  std::uint16_t opcode{static_cast<std::uint16_t>(high << 8 | low)};
  pc += 0x2;

  return opcode;
}

void Chip8::cycle() {

  std::uint16_t opcode{fetch()};

  std::uint8_t nibble_kind{static_cast<std::uint8_t>((opcode & 0xF000) >> 12)};
  std::uint8_t nibble_x{static_cast<std::uint8_t>((opcode & 0x0F00) >> 8)};
  std::uint8_t nibble_y{static_cast<std::uint8_t>((opcode & 0x00F0) >> 4)};
  std::uint8_t nibble_n{static_cast<std::uint8_t>(opcode & 0x000F)};
  std::uint8_t byte_nn{static_cast<std::uint8_t>((opcode & 0x00FF))};
  std::uint16_t addr_nnn{static_cast<std::uint16_t>((opcode & 0x0FFF))};

  switch (nibble_kind) {
  case 0x0:
    if (opcode == 0x00E0)
      display.fill(false);
    break;

  case 0x1:
    pc = addr_nnn;
    break;

  case 0x6:
    V[nibble_x] = byte_nn;
    break;

  case 0x7:
    V[nibble_x] += byte_nn;
    break;

  case 0xA:
    I = addr_nnn;
    break;

  case 0xD: {
    const int x = V[nibble_x] % screen_width;
    const int y = V[nibble_y] % screen_height;
    V[0xF] = 0;

    std::cerr << "draw x=" << x << " y=" << y << " n=" << int(nibble_n)
              << " I=0x" << std::hex << I << std::dec << '\n';

    for (int row = 0; row < nibble_n; ++row) {
      const int screen_y = y + row;
      if (screen_y >= screen_height)
        break;

      const std::uint8_t sprite_byte = memory.at(I + row);

      std::uint64_t bits = static_cast<std::uint64_t>(sprite_byte) << 56;
      bits >>= x;

      if (display[screen_y] & bits)
        V[0xF] = 1;

      display[screen_y] ^= bits;
    }
    break;
  }

  default:
    break;
  }
}

// tick_timers

bool Chip8::pixel(int x, int y) const {
  return ((display[y] >> (63 - x)) & 1) != 0;
}
