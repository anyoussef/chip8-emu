#include "chip8.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_init.h>
#include <iostream>

static int map_key(SDL_Scancode sc) {
  switch (sc) {
  case SDL_SCANCODE_1:
    return 0x1;
  case SDL_SCANCODE_2:
    return 0x2;
  case SDL_SCANCODE_3:
    return 0x3;
  case SDL_SCANCODE_4:
    return 0xC;
  case SDL_SCANCODE_Q:
    return 0x4;
  case SDL_SCANCODE_W:
    return 0x5;
  case SDL_SCANCODE_E:
    return 0x6;
  case SDL_SCANCODE_R:
    return 0xD;
  case SDL_SCANCODE_A:
    return 0x7;
  case SDL_SCANCODE_S:
    return 0x8;
  case SDL_SCANCODE_D:
    return 0x9;
  case SDL_SCANCODE_F:
    return 0xE;
  case SDL_SCANCODE_Z:
    return 0xA;
  case SDL_SCANCODE_X:
    return 0x0;
  case SDL_SCANCODE_C:
    return 0xB;
  case SDL_SCANCODE_V:
    return 0xF;
  default:
    return -1;
  }
}

int main(int argc, char *argv[]) {

  if (!SDL_Init(SDL_INIT_VIDEO)) {
    std::cerr << SDL_GetError() << "\n";
    return 1;
  }

  if (!SDL_Init(SDL_INIT_AUDIO)) {
    std::cerr << SDL_GetError() << "\n";
    return 1;
  }

  static constexpr uint8_t scaler = 20;
  SDL_Window *p_window = SDL_CreateWindow("Chip8", Chip8::screen_width * scaler,
                                          Chip8::screen_height * scaler, 0);
  SDL_Renderer *p_renderer = SDL_CreateRenderer(p_window, nullptr);

  if (p_window == nullptr) {
    std::cerr << SDL_GetError() << "\n";
    return 1;
  }

  if (p_renderer == nullptr) {
    std::cerr << SDL_GetError() << "\n";
    return 1;
  }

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
  std::array<bool, Chip8::screen_width * Chip8::screen_height> previous{};

  bool running = true;
  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_EVENT_QUIT)
        running = false;

      if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
        const int key = map_key(event.key.scancode);
        if (key >= 0)
          chip8.set_key(static_cast<std::size_t>(key),
                        event.type == SDL_EVENT_KEY_DOWN);
      }
    }

    for (int i = 0; i < cycles_per_tick; ++i)
      chip8.cycle();
    chip8.tick_timers();

    SDL_SetRenderDrawColor(p_renderer, 0, 0, 0, 255);
    SDL_RenderClear(p_renderer);

    SDL_SetRenderDrawColor(p_renderer, 255, 255, 255, 255);
    for (size_t row = 0; row < Chip8::screen_height; ++row) {
      for (size_t col = 0; col < Chip8::screen_width; ++col) {
        const std::size_t idx = row * Chip8::screen_width + col;
        const bool lit = chip8.pixel(col, row);

        if (lit || previous[idx]) {
          // fill the rectangle, as now
          SDL_FRect rect{static_cast<float>(col * scaler),
                         static_cast<float>(row * scaler),
                         static_cast<float>(scaler),
                         static_cast<float>(scaler)};
          SDL_RenderFillRect(p_renderer, &rect);
        }

        previous[idx] = lit;
      }
    }

    SDL_RenderPresent(p_renderer);
    SDL_Delay(16);
  }
  SDL_DestroyRenderer(p_renderer);
  SDL_DestroyWindow(p_window);
  SDL_Quit();

  return 0;
}
