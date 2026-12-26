// Grafik der Mini-CPU. Zeichnet nur, was der CpuState vorgibt – keine CPU-Logik.
#pragma once
#include "lgfx_config.h"
#include "cpu.h"

// Merkt sich die letzten Taktflanken für die laufende CLOCK-Welle
class ClockTrace {
public:
  static constexpr int N = 8;
  void addTick(uint32_t t) { ticks_[head_] = t; head_ = (head_ + 1) % N; if (count_ < N) count_++; }
  void clear() { count_ = 0; head_ = 0; }
  int count() const { return count_; }
  uint32_t tick(int i) const { return ticks_[(head_ - 1 - i + N) % N]; }  // 0 = neueste
private:
  uint32_t ticks_[N] = {};
  int head_ = 0, count_ = 0;
};

struct UiStatus {
  bool paused     = false;
  bool singleStep = false;
  uint8_t program = 1;        // Programmnummer (ab 1), steht unten rechts als "P1"
};

class Renderer {
public:
  explicit Renderer(LGFX_Sprite& canvas) : g_(canvas) {}

  // Startbildschirm, t = 0..1 Fortschritt
  // (mit Nummer und Name des Programms, das danach beginnt)
  void drawSplash(float t, uint8_t programNo, const char* programName);

  // Ein komplettes Frame.
  //  progress: wie weit der aktuelle Mikroschritt ist (0..1)
  //  simNow:   Animationszeit in ms (steht bei Pause still)
  void drawFrame(const Cpu& cpu, float progress, uint32_t simNow,
                 const ClockTrace& clock, const UiStatus& ui);

  // WLAN-Infoschirm: erste Zeile Titel, danach Zeilen "Bezeichnung\tWert" (siehe App::showInfo)
  void drawInfo(const char* text);

private:
  void drawClock(const CpuState& s, float progress, uint32_t simNow, const ClockTrace& clock,
                 const UiStatus& ui);
  void drawRam(const Cpu& cpu, const CpuState& s, float progress);
  void drawMar(const CpuState& s, float progress);
  void drawChip(const CpuState& s, float progress);
  void drawWires(const CpuState& s, float progress);
  void drawRegisters(const CpuState& s, float progress);
  void drawAlu(const CpuState& s, float progress);
  void drawOut(const CpuState& s, float progress);
  void drawPacket(const CpuState& s, float progress);
  void drawPhase(const CpuState& s, float progress, const UiStatus& ui);

  void drawBox(int x, int y, int w, int h, bool active, uint32_t color, bool thick = true);

  LGFX_Sprite& g_;
};
