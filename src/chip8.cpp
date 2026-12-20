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

  // The opcode contains information about what to do next
  // isolate the important bits to process in the switch case
  std::uint8_t nibble_kind{static_cast<std::uint8_t>((opcode & 0xF000) >> 12)};
  std::uint8_t nibble_x{static_cast<std::uint8_t>((opcode & 0x0F00) >> 8)};
  std::uint8_t nibble_y{static_cast<std::uint8_t>((opcode & 0x00F0) >> 4)};
  std::uint8_t nibble_n{static_cast<std::uint8_t>(opcode & 0x000F)};
  std::uint8_t byte_nn{static_cast<std::uint8_t>(opcode & 0x00FF)};
  std::uint16_t addr_nnn{static_cast<std::uint16_t>(opcode & 0x0FFF)};

  switch (nibble_kind) {

    // 0x0NNN
  case 0x0:
    if (opcode == 0x00E0) {
      display.fill(0);
    } else if (opcode == 0x00EE) {
      if (sp == 0x00)
        return;
      sp--;
      pc = stack[sp];
    }
    break;

  case 0x1:
    pc = addr_nnn;
    break;

  case 0x2:
    if (sp == 0x10)
      return;

    stack[sp] = pc;
    sp++;
    pc = addr_nnn;
    break;

  case 0x3:
    // skips the next instruction if VX equals NN
    // 3XNN

    if (V[nibble_x] == byte_nn)
      pc += 2;

    break;

  case 0x4:
    // Skips the next instruction if VX does not equal NN
    // 4xNN

    if (V[nibble_x] != byte_nn)
      pc += 2;

    break;

  case 0x5:
    // Skips the next instruction if VX equals VY
    // 5XY0

    if (V[nibble_x] == V[nibble_y])
      pc += 2;

    break;

  case 0x6:
    V[nibble_x] = byte_nn;
    break;

  case 0x7:
    V[nibble_x] += byte_nn;
    break;

  case 0x8:
    switch (nibble_n) {
    case 0x0:
      // Sets VX to the value of VY
      // VX = VY
      V[nibble_x] = V[nibble_y];
      break;
    case 0x1:
      // Sets VX to VX or VY
      // VX |= VY
      V[nibble_x] |= V[nibble_y];
      break;
    case 0x2:
      // Sets VX to VX and VY
      // VX &= VY
      V[nibble_x] &= V[nibble_y];
      break;
    case 0x3:
      // Sets VX to VX xor VY
      // VX ^= VY
      V[nibble_x] ^= V[nibble_y];
      break;
    case 0x4: {
      // Adds VY and VX. VF is set to 1 when there's an overflow
      // and to 0 when there is not
      // VX += VY
      const std::uint16_t sum = V[nibble_x] + V[nibble_y];
      V[nibble_x] = static_cast<std::uint8_t>(sum & 0xFF);
      V[0xF] = (sum > 0xFF) ? 1 : 0;
      break;
    }
    case 0x5: {
      // Subtracts VY from VX. VF is set to 0 when there's a borrow and to
      // 1 when there is not VX -= VY
      const std::uint8_t vx = V[nibble_x];
      const std::uint8_t vy = V[nibble_y];
      V[nibble_x] = static_cast<std::uint8_t>(vx - vy);
      V[0xF] = (vx >= vy) ? 1 : 0;
      break;
    }
    case 0x6: {
      // Shifts VX right by one. VF is set to the bit that was shifted out
      // 0b10000000 VX >>= 1
      const std::uint8_t bit = V[nibble_x] & 0x01;
      V[nibble_x] >>= 1;
      V[0xF] = bit;
      break;
    }
    case 0x7: {
      // Sets VX to VY minus VX. VF is set to 0 when there's a borrow and
      // to 1 when there is not VX = VY - VX
      const std::uint8_t vx = V[nibble_x];
      const std::uint8_t vy = V[nibble_y];
      V[nibble_x] = static_cast<std::uint8_t>(vy - vx);
      V[0xF] = (vy >= vx) ? 1 : 0;
      break;
    }
    case 0xE: {
      // Shifts VX left by one. VF is set to the bit that was shifted out
      // VX <<= 1
      const std::uint8_t bit = V[nibble_x] >> 7;
      V[nibble_x] <<= 1;
      V[0xF] = bit;
      break;
    }
    default:
      break;
    }
    break;

  case 0x9:
    // Skips the next instruction if VX does not equal VY
    // VX != VY

    if (V[nibble_x] != V[nibble_y])
      pc += 2;

    break;

  case 0xA:
    I = addr_nnn;
    break;

  case 0xB:
    // Jumps to the address NNN plus V0
    // PC = V0 + NNN
    pc = V[0x00] + addr_nnn;
    break;

  case 0xC:
    // Sets VX to the result of a bitwise and operation on a random number
    // (typicallyL 0 to 255) and NN
    // Vx = rand() & nn
    V[nibble_x] = static_cast<std::uint8_t>(byte_dist(rng) & byte_nn);
    break;

  case 0xD: {
    const std::size_t x = V[nibble_x] % screen_width;
    const std::size_t y = V[nibble_y] % screen_height;
    V[0xF] = 0;

    for (std::size_t row = 0; row < nibble_n; ++row) {
      const std::size_t screen_y = y + row;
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

  case 0xE:
    switch (byte_nn) {
    case 0x9E:
      // Skips the next instruction if the key stored in VX is pressed
      if (keypad[V[nibble_x] & 0x0F])
        pc += 2;
      break;

    case 0xA1:
      // Skips the next instruction if the key stored in VX is not pressed
      if (!keypad[V[nibble_x] & 0x0F])
        pc += 2;
      break;

    default:
      break;
    }
    break;

  case 0xF:
    switch (byte_nn) {
    case 0x07:
      // Sets VX to the value of the delay timer
      // Vx = get_delay()
      V[nibble_x] = delay_timer;
      break;

    case 0x0A: {
      // Waits for a key press and stores it in VX. Timers keep running
      bool pressed = false;
      for (std::size_t key = 0; key < keypad.size(); ++key) {
        if (keypad[key]) {
          V[nibble_x] = static_cast<std::uint8_t>(key);
          pressed = true;
          break;
        }
      }
      if (!pressed)
        pc -= 2; // repeat this instruction next cycle
      break;
    }

    case 0x15:
      // Sets delay timer to VX
      // delay_timer(Vx)
      delay_timer = V[nibble_x];
      break;

    case 0x18:
      // Sets the sound timer to VX
      // sound_timer(Vx)
      sound_timer = V[nibble_x];
      break;

    case 0x1E:
      // Adds VX to I. VF is not affected
      // I += Vx
      I += static_cast<std::uint16_t>(V[nibble_x]);
      break;

    case 0x29:
      // Sets I to the location of the sprint for the character in VX (only
      // consider the lowest nibble). Characters 0-F (in hexadecimal) are
      // represented by a 4x5 font
      // I = sprite_addr[Vx]
      I = static_cast<uint16_t>(font_start + (V[nibble_x] & 0x0F) * 5);
      break;

    case 0x33: {
      // Stores the binary-coded decimal representation of VX, with the
      // hundreds digit in memory at location in I, the tens digit at location
      // I+1, and the ones digit at location I+2.
      const std::uint8_t value = V[nibble_x];
      const std::uint8_t hundreds = static_cast<std::uint8_t>(value / 100);
      const std::uint8_t tens = static_cast<std::uint8_t>((value / 10) % 10);
      const std::uint8_t ones = static_cast<std::uint8_t>(value % 10);

      memory.at(I + 0) = hundreds;
      memory.at(I + 1) = tens;
      memory.at(I + 2) = ones;
      break;
    }

    case 0x55:
      // Stores from V0 to VX (including VX) in memory, starting at address
      // I. The offset from I is increased by 1 for each value written, but I
      // itself is left unmodified.
      // reg_dump(Vx, &I)

      for (size_t i = 0; i <= nibble_x; ++i) {
        memory.at(I + i) = V[i];
      }

      break;

    case 0x65:
      // Fills from V0 to VX (including VX) with values from memory,
      // starting at address I. The offset from I is increased by 1 for each
      // value read, but I itself is left unmodified.
      for (std::size_t i = 0; i <= nibble_x; ++i) {
        V[i] = memory.at(I + i);
      }
      break;

    default:
      break;
    }
    break;

  default:
    break;
  }
}

void Chip8::tick_timers() {
  if (delay_timer > 0)
    delay_timer--;
  if (sound_timer > 0)
    sound_timer--;
}

bool Chip8::pixel(std::size_t x, std::size_t y) const {
  return ((display[y] >> (63 - x)) & 1) != 0;
}

void Chip8::set_key(std::size_t key, bool pressed) {
  if (key >= keypad.size())
    return;
  keypad[key] = pressed;
}
