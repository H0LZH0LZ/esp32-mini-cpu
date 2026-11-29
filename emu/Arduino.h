// Browser-Emulation: Ersatz für die Teile des Arduino-Cores, die mini_cpu benutzt.
// Zeit, BOOT-Taste, RGB-LED und Serial gehen über emu.cpp an JavaScript.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#ifndef PI
#define PI 3.14159265358979323846f
#endif
#define LOW  0
#define HIGH 1
#define INPUT_PULLUP 2
#define F(s) (s)

template <typename A, typename B> inline auto max(A a, B b) -> decltype(a + b) { return a > b ? a : b; }
template <typename A, typename B> inline auto min(A a, B b) -> decltype(a + b) { return a < b ? a : b; }

uint32_t millis();
void pinMode(int pin, int mode);
int  digitalRead(int pin);
void rgbLedWrite(int pin, uint8_t r, uint8_t g, uint8_t b);

class EmuSerial {
public:
  void begin(uint32_t) {}
  void print(const char* s);
  void println(const char* s = "") { print(s); print("\n"); }
  void printf(const char* fmt, ...) __attribute__((format(printf, 2, 3)));
  size_t write(const uint8_t*, size_t n) { return n; }   // Screenshot-Daten: im Browser unnötig
  void flush() {}
  int available();
  int read();
};
extern EmuSerial Serial;
