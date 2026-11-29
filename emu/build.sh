#!/usr/bin/env bash
# Baut die Browser-Emulation der Mini-CPU (WebAssembly) nach web/emu/.
#
#   bash emu/build.sh [ausgabeordner]
#
# Übersetzt den Firmware-Code aus mini_cpu/ unverändert (app, cpu, render,
# seg7, led – ohne mini_cpu.ino, das nur die Hardware bedient; seine Rolle
# übernimmt emu/emu.cpp). Nur lgfx_config.h, board.h und Arduino.h kommen aus emu/ (Nachbau der benutzten LovyanGFX- und
# Arduino-Funktionen). Compiler: Zig (bringt clang und die WASI-libc mit),
# z. B. "pip install ziglang" – dann reicht ZIG="python3 -m ziglang".
set -euo pipefail
cd "$(dirname "$0")/.."

ZIG="${ZIG:-python3 -m ziglang}"
OUT="${1:-web/emu}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

# Firmware-Quellen kopieren, Hardware-Header durch die Emulation ersetzen
cp mini_cpu/*.h mini_cpu/*.cpp "$TMP/"
cp emu/lgfx_config.h emu/board.h emu/glcdfont.h emu/Font8x8C64.h emu/emu.cpp "$TMP/"

mkdir -p "$OUT"
# shellcheck disable=SC2086
$ZIG c++ -target wasm32-wasi -O2 -std=c++17 -fno-exceptions -fno-rtti \
  -mexec-model=reactor -I emu -include Arduino.h \
  -Wall -Wno-unused-function -Wl,--strip-all \
  -o "$OUT/mini_cpu.wasm" \
  "$TMP"/emu.cpp "$TMP"/app.cpp "$TMP"/cpu.cpp "$TMP"/render.cpp \
  "$TMP"/seg7.cpp "$TMP"/led.cpp
echo "Fertig: $OUT/mini_cpu.wasm ($(wc -c < "$OUT/mini_cpu.wasm") Bytes)"
