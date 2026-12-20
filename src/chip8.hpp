#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <random>

class Chip8 {
public:
  Chip8();
  [[nodiscard]] bool load_rom(const std::filesystem::path &);
  std::uint16_t fetch();
  void cycle();
  void tick_timers();
  bool pixel(std::size_t x, std::size_t y) const;
  void set_key(std::size_t key, bool pressed);

  static constexpr std::uint16_t mem_size = 4096;

  static constexpr std::uint8_t screen_width = 64;
  static constexpr std::uint8_t screen_height = 32;

  static constexpr std::uint16_t font_start = 0x050;
  static constexpr std::uint16_t program_start = 0x200;

private:
  std::array<std::uint8_t, mem_size> memory{};
  std::array<std::uint8_t, 16> V{};
  std::uint16_t pc{program_start};
  std::uint16_t I{0x00};
  std::array<std::uint16_t, 16> stack{};
  std::uint8_t sp{0x00};
  std::uint8_t delay_timer{0x00};
  std::uint8_t sound_timer{0x00};
  std::array<uint64_t, (screen_width * screen_height)> display{};
  std::array<bool, 16> keypad{};

  std::mt19937 rng{std::random_device{}()};
  std::uniform_int_distribution<int> byte_dist{0, 255};
};
