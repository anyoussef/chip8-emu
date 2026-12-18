#include "chip8.hpp"

#include <algorithm>
#include <fstream>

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
