# CHIP-8 Emulator

A CHIP-8 emulator written in C++20 with SDL3 for the window and keyboard input.

<!-- TODO: add a screenshot or GIF of Pong running -->

## Features

- Full CHIP-8 instruction set (all 35 opcodes)
- 64×32 display drawn in an SDL3 window
- 60 Hz delay and sound timers
- 16-key hex keypad mapped onto the left side of a QWERTY keyboard
- Emulator core is separate from the frontend: `Chip8` has no SDL dependency
- Bounds-checked memory access, so a bad ROM throws instead of corrupting memory

## Design notes

**Bitboard display.** The screen is stored as 32 `uint64_t` values, one per row, so a 64-pixel row fits exactly in one word. `DXYN` places a sprite byte at the right column with a single shift. Collision detection is one AND against the existing row, and drawing is one XOR. Pixels that shift off the right edge are clipped for free.

**Frame loop.** Each pass through the main loop is one 60 Hz frame. It polls input, runs a fixed number of CPU cycles, ticks the timers once, draws the screen, and sleeps for about 16 ms. The CPU speed is `cycles_per_tick` in `src/main.cpp`.

**Flicker reduction.** CHIP-8 draws with XOR, so games erase and redraw sprites, and a frame rendered in between shows a missing sprite. The renderer draws a pixel if it is lit now or was lit in the previous frame. This lives in `main.cpp`, so the core still produces the exact screen.

**Behavior choices.** Where CHIP-8 interpreters differ, this emulator follows the common modern behavior:

- `8XY6` and `8XYE` shift `VX` in place and ignore `VY`
- `FX55` and `FX65` leave `I` unchanged
- `8XY1`, `8XY2` and `8XY3` do not reset `VF`
- `BNNN` jumps to `NNN + V0`
- Sprites clip at the screen edges
- Drawing is not limited to one sprite per frame

## Testing

Checked against [Timendus's CHIP-8 test suite](https://github.com/Timendus/chip8-test-suite):

| ROM | Result |
|---|---|
| `1-chip8-logo` | passes |
| `2-ibm-logo` | passes |
| `3-corax+` | passes |
| `4-flags` | passes |
| `6-keypad` | passes |
| `5-quirks` | runs with the behaviors listed above; the original-hardware options show as mismatches |

Also plays Pong.

## Building

The project uses a Nix flake for the toolchain (clang, CMake, Ninja, SDL3).

```sh
nix develop
cmake -S . -B build -G Ninja
cmake --build build
```

Without Nix, install a C++20 compiler, CMake and SDL3 and run the same CMake commands.

## Running

```sh
./build/chip8 path/to/rom.ch8
```

ROMs are not included in this repository. To download the test ROMs into `roms/`:

```sh
mkdir -p roms
base=https://raw.githubusercontent.com/Timendus/chip8-test-suite/main/bin
for rom in 1-chip8-logo 2-ibm-logo 3-corax+ 4-flags 5-quirks 6-keypad 7-beep; do
  curl -fL -o "roms/$rom.ch8" "$base/$rom.ch8"
done
```

Then run one, for example `./build/chip8 roms/2-ibm-logo.ch8`.

## Controls

The CHIP-8 keypad maps onto the left of the keyboard:

```
CHIP-8:        Keyboard:
1 2 3 C        1 2 3 4
4 5 6 D        Q W E R
7 8 9 E        A S D F
A 0 B F        Z X C V
```

## Project layout

```
src/chip8.hpp   emulator state and interface
src/chip8.cpp   fetch/decode/execute, ROM loading, timers
src/main.cpp    SDL window, input, frame loop
flake.nix       dev environment
CMakeLists.txt  build
```

## Not implemented

- Sound output (the sound timer runs, but there is no beep)
- SUPER-CHIP and XO-CHIP extensions
- Switchable quirk profiles

## Acknowledgements

Test ROMs by [Timendus](https://github.com/Timendus/chip8-test-suite).
