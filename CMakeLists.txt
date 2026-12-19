cmake_minimum_required(VERSION 3.20)
project(chip8 CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(chip8 src/main.cpp src/chip8.cpp)
find_package(SDL3 REQUIRED CONFIG)
target_link_libraries(chip8 PRIVATE SDL3::SDL3)

target_compile_options(chip8 PRIVATE
  -Wall -Wextra -Wconversion)
