// Browser-Emulation: Ersatz für mini_cpu/board.h (keine echten Pins).
#pragma once
#define BOARD_NAME "Browser-Emulation"
#define BOARD_CHIP "WebAssembly"
namespace board {
constexpr int LED_PIN = 1;   // nur Kennungen für Arduino.h (emu)
constexpr int BTN_PIN = 2;
constexpr int BTN2_PIN = 3;   // KEY (wie beim T-Display-S3), in der Demo als Knopf
}  // namespace board
