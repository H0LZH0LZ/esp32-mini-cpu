#include "render.h"
#include "layout.h"
#include "config.h"
#include "seg7.h"
#include "spleen_fonts.h"
#include "raleway_font.h"
#include <stdio.h>
#include <string.h>

using namespace L;

// Schriften: Spleen 5x8 für fast alles, 8x16 für Phasenwort und Titel
// (GFXfont: Vorschub je Zeichen, M/W sind breiter – Breiten mit textWidth())
// (mini_cpu/spleen_fonts.h, erzeugt von tools/make_spleen_font.py)
static const auto* const FONT_S = &SPLEEN_5X8;
static const auto* const FONT_L = &SPLEEN_8X16;

// =========================================================================
// Hilfsfunktionen
// =========================================================================

// Farbmischung in RGB888: t = 0 -> a, t = 1 -> b
static uint32_t blend(uint32_t a, uint32_t b, float t) {
  if (t <= 0) return a;
  if (t >= 1) return b;
  auto ch = [&](int shift) {
    const int ca = (a >> shift) & 0xFF, cb = (b >> shift) & 0xFF;
    return uint32_t(ca + (cb - ca) * t) & 0xFF;
  };
  return (ch(16) << 16) | (ch(8) << 8) | ch(0);
}

static float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
static float smooth(float t) { t = clamp01(t); return t * t * (3 - 2 * t); }

static uint32_t phaseColor(Phase p) {
  switch (p) {
    case Phase::Tick:     return C::YELLOW;
    case Phase::Pc:       return C::CYAN;
    case Phase::Fetch:    return C::GREEN;
    case Phase::Decode:   return C::ORANGE;
    case Phase::Execute:  return C::MAGENTA;
    case Phase::PcInc:    return C::CYAN;
    case Phase::Jump:     return C::CYAN;
    case Phase::Idle:     return C::IDLE_COL;
    case Phase::Overflow: return C::RED;
  }
  return C::VALUE;
}

// Farbe der aktiven Leitung und des Datenpakets: Phasenfarbe, außer wie im
// Original A -> OUT gelb (Farbe von OUT) und IR -> PC (Sprung) cyan (Farbe des PC).
static uint32_t transferColor(const CpuState& s) {
  if (s.transfer == Transfer::AToOut) return C::OUT_COL;
  if (s.transfer == Transfer::IrToPc) return C::PC_COL;
  return phaseColor(s.phase);
}

// Zeitfenster des (Haupt-)Datenpakets. ADD: das Ergebnis-Paket ALU -> A
static float packetStart(const CpuState& s) {
  return s.transfer == Transfer::AluToA ? ADD_OUT_START : PACKET_START;
}

// Deckkraft eines Pakets bei Anteil t (0..1) seines Wegs: ein- und ausblenden
static float packetAlpha(float t) {
  return min(clamp01(t / PACKET_FADE), clamp01((1.0f - t) / PACKET_FADE));
}

// Zeitpunkt (Anteil des Schritts), ab dem der neue Wert im Ziel steht
static float arriveAt(const CpuState& s) {
  return s.transfer == Transfer::None ? NOBUS_ARRIVE : PACKET_END;
}

// Stärke des Aufblitzens (1 -> 0) direkt nach dem Wertwechsel
static float flashAmount(bool changed, float progress, float arrive, float len) {
  if (!changed || progress < arrive || progress >= arrive + len) return 0;
  return 1.0f - (progress - arrive) / len;
}

static void formatBinary(uint8_t v, char* out) {   // "0001 0101"
  int k = 0;
  for (int bit = 7; bit >= 0; bit--) {
    out[k++] = (v >> bit) & 1 ? '1' : '0';
    if (bit == 4) out[k++] = ' ';
  }
  out[k] = 0;
}

// -------------------------------------------------------------------------
// Leitungen als Polylinien. Datenpakete laufen vom ersten zum letzten Punkt.
// -------------------------------------------------------------------------
struct Pt { int16_t x, y; };
struct Path { const Pt* pts; uint8_t n; };

static constexpr int RAM_R  = RAM_X + RAM_W;        // rechte RAM-Kante
static constexpr int COL_LR = COL_L_X + COL_L_W;    // rechte Kante linke Spalte
static constexpr int COL_RR = COL_R_X + COL_R_W;    // rechte Kante rechte Spalte

// PC -> MAR -> RAM (die Adresse läuft durch den MAR-Kasten bis zum RAM)
static const Pt P_ADDR[]   = {{COL_L_X, ROW1_CY}, {RAM_R, ROW1_CY}};
// IR-Operand als Adresse: links aus dem IR, an der Chipkante hoch, über den MAR zum RAM
static const Pt P_IR_MAR[] = {{COL_L_X, IR_MAR_Y}, {MAR_LANE_X, IR_MAR_Y}, {MAR_LANE_X, ROW1_CY}, {RAM_R, ROW1_CY}};
static const Pt P_DATA[]   = {{RAM_R, ROW2_CY}, {COL_L_X, ROW2_CY}};
// RAM <-> A/B: über den DATA-Bus, durch das IR hindurch auf den internen Bus
static const Pt P_A_RAM[]  = {{COL_R_X, ROW1_CY}, {BUS_X, ROW1_CY}, {BUS_X, ROW2_CY}, {COL_L_X, ROW2_CY}, {RAM_R, ROW2_CY}};
static const Pt P_RAM_B[]  = {{RAM_R, ROW2_CY}, {COL_L_X, ROW2_CY}, {BUS_X, ROW2_CY}, {BUS_X, ROW3_CY}, {COL_R_X, ROW3_CY}};
static const Pt P_IR_A[]   = {{COL_LR, ROW2_CY}, {BUS_X, ROW2_CY}, {BUS_X, ROW1_CY}, {COL_R_X, ROW1_CY}};
static const Pt P_IR_B[]   = {{COL_LR, ROW2_CY}, {BUS_X, ROW2_CY}, {BUS_X, ROW3_CY}, {COL_R_X, ROW3_CY}};
static const Pt P_ALU_A[]  = {{ALU_X0, ROW2_CY}, {BUS_X, ROW2_CY}, {BUS_X, ROW1_CY}, {COL_R_X, ROW1_CY}};
static const Pt P_A_OUT[]  = {{COL_RR, ROW1_CY}, {OUT_X, ROW1_CY}};
static const Pt P_IR_PC[]  = {{COL_LR, ROW2_CY}, {BUS_X, ROW2_CY}, {BUS_X, ROW1_CY}, {COL_LR, ROW1_CY}};

// ADD: Operanden aus A (oben) und B (unten) in die ALU
static const Pt P_A_ALU[] = {{ALU_IN_X, ROW1_Y + ROW1_H - 4}, {ALU_IN_X, ROW2_CY - 6}};
static const Pt P_B_ALU[] = {{ALU_IN_X, ROW3_Y + 4}, {ALU_IN_X, ROW2_CY + 6}};

static Path pathFor(Transfer t) {
  switch (t) {
    case Transfer::PcToMar: return {P_ADDR, 2};
    case Transfer::IrToMar: return {P_IR_MAR, 4};
    case Transfer::RamToIr: return {P_DATA, 2};
    case Transfer::AToRam:  return {P_A_RAM, 5};
    case Transfer::RamToB:  return {P_RAM_B, 5};
    case Transfer::IrToA:   return {P_IR_A, 4};
    case Transfer::IrToB:   return {P_IR_B, 4};
    case Transfer::AluToA:  return {P_ALU_A, 4};
    case Transfer::AToOut:  return {P_A_OUT, 2};
    case Transfer::IrToPc:  return {P_IR_PC, 4};
    default:                return {nullptr, 0};
  }
}

static int segLen(const Pt& a, const Pt& b) { return abs(b.x - a.x) + abs(b.y - a.y); }  // nur waagrecht/senkrecht

static int pathLength(const Path& p) {
  int len = 0;
  for (int i = 1; i < p.n; i++) len += segLen(p.pts[i - 1], p.pts[i]);
  return len;
}

// Punkt bei Anteil f (0..1) der Pfadlänge
static void pointOnPath(const Path& p, float f, int& x, int& y) {
  float remaining = clamp01(f) * pathLength(p);
  for (int i = 1; i < p.n; i++) {
    const Pt& a = p.pts[i - 1];
    const Pt& b = p.pts[i];
    const int len = segLen(a, b);
    if (remaining <= len || i == p.n - 1) {
      const float k = len ? remaining / len : 0;
      x = a.x + int((b.x - a.x) * clamp01(k));
      y = a.y + int((b.y - a.y) * clamp01(k));
      return;
    }
    remaining -= len;
  }
  x = p.pts[0].x; y = p.pts[0].y;
}

// Waagrechtes/senkrechtes Linienstück mit Dicke 1 oder 3
static void drawSeg(LGFX_Sprite& g, int x0, int y0, int x1, int y1, uint32_t col, bool thick) {
  const int lx = min(x0, x1), ly = min(y0, y1);
  const int w = abs(x1 - x0) + 1, h = abs(y1 - y0) + 1;
  if (!thick)       g.fillRect(lx, ly, w, h, col);
  else if (y0 == y1) g.fillRect(lx, ly - 1, w, 3, col);
  else              g.fillRect(lx - 1, ly, 3, h, col);
}

// Pfad vom Anfang bis Anteil f zeichnen
static void drawPathPart(LGFX_Sprite& g, const Path& p, float f, uint32_t col, bool thick) {
  float remaining = clamp01(f) * pathLength(p);
  for (int i = 1; i < p.n && remaining > 0; i++) {
    const Pt& a = p.pts[i - 1];
    const Pt& b = p.pts[i];
    const int len = segLen(a, b);
    const float k = len ? min(1.0f, remaining / len) : 1.0f;
    drawSeg(g, a.x, a.y, a.x + int((b.x - a.x) * k), a.y + int((b.y - a.y) * k), col, thick);
    remaining -= len;
  }
}

// y-Koordinate der schrägen ALU-Ober-/Unterkante an Position x
static int aluEdgeY(int x, bool top) {
  const float k = float(x - ALU_X0) / (ALU_X1 - ALU_X0);
  return top ? int(ALU_TIP_Y0 - (ALU_TIP_Y0 - ROW2_Y) * k + 0.5f)
             : int(ALU_TIP_Y1 + (ROW2_Y + ROW2_H - ALU_TIP_Y1) * k + 0.5f);
}

// =========================================================================
// Renderer
// =========================================================================

// Bauteil-Rahmen: immer in der Identitätsfarbe, inaktiv gedimmt,
// aktiv hell mit doppeltem Rahmen (innen dunkler) und leicht gefülltem Hintergrund (Glow)
void Renderer::drawBox(int x, int y, int w, int h, bool active, uint32_t color, bool thick) {
  if (active) {
    // Glow wie im Original: außen die volle Farbe, die zweite Linie innen
    // eine Stufe dunkler, dann die leicht eingefärbte Fläche
    const uint32_t fill = blend(C::BG, color, 0.18f);
    g_.fillRoundRect(x, y, w, h, BOX_RADIUS, fill);
    g_.drawRoundRect(x, y, w, h, BOX_RADIUS, color);
    if (thick) g_.drawRoundRect(x + 1, y + 1, w - 2, h - 2, BOX_RADIUS - 1, blend(fill, color, BOX_GLOW_INNER));
  } else {
    g_.fillRoundRect(x, y, w, h, BOX_RADIUS, C::BG);   // Leitungen unter dem Kasten verdecken
    g_.drawRoundRect(x, y, w, h, BOX_RADIUS, blend(C::BG, color, C::DIM));
  }
}

// Innenfläche eines Kastens füllen (Aufblitzen), passend zu den runden Ecken
static void fillInner(LGFX_Sprite& g, int x, int y, int w, int h, uint32_t col) {
  g.fillRoundRect(x + 2, y + 2, w - 4, h - 4, BOX_RADIUS - 2, col);
}

// Beschriftung in Identitätsfarbe: aktiv voll, inaktiv etwas gedämpft
static uint32_t labelColor(uint32_t identity, bool active) {
  return active ? identity : blend(C::BG, identity, 0.8f);
}

void Renderer::drawSplash(float t, uint8_t programNo, const char* programName) {
  g_.fillScreen(C::BG);
  const int cx = SCREEN_W / 2;

  // Titel und Untertitel schlicht im Grün des Ladebalkens; Titel in einer Zeile
  // (Spleen 8x16 doppelt: 14 Zeichen x 16 px = 224 px)
  g_.setFont(FONT_L);
  g_.setTextDatum(textdatum_t::middle_center);
  g_.setTextColor(C::GREEN);
  g_.setTextSize(2);
  g_.drawString("ESP32 MINI CPU", cx, SPLASH_TITLE_Y);
  g_.setTextSize(1);
  g_.drawString("SAP-1 STYLE  //  " BOARD_CHIP, cx, SPLASH_SUB_Y);

  // Programm, das gleich beginnt: gleiche Schrift, Farbe und Schreibweise wie darüber
  char line[40];
  snprintf(line, sizeof(line), "PROGRAM %u  //  %s", programNo, programName);
  for (char* p = line; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 'a' - 'A';
  g_.drawString(line, cx, SPLASH_PROG_Y);

  // Ladebalken aus "Chip-Pins"
  constexpr int BAR_X = 60, BAR_W = 200, BAR_Y = SPLASH_BAR_Y, PIN_STEP = 6;
  const int lit = int(smooth(t) * BAR_W);
  for (int x = 0; x < BAR_W; x += PIN_STEP) {
    g_.fillRect(BAR_X + x, BAR_Y, PIN_STEP - 2, 8, x < lit ? C::GREEN : C::BUS_IDLE);
  }
}

// ---- Raleway geglättet (nur WLAN-Infoschirm, einfarbiger Hintergrund) ----------
// Nächstes Zeichen aus UTF-8 (unbekannte Folgen werden zu '?')
static uint16_t nextCp(const char*& p) {
  const uint8_t c = uint8_t(*p++);
  if (c < 0x80) return c;
  if ((c & 0xE0) == 0xC0 && (uint8_t(*p) & 0xC0) == 0x80) return uint16_t(((c & 0x1F) << 6) | (uint8_t(*p++) & 0x3F));
  while ((uint8_t(*p) & 0xC0) == 0x80) p++;
  return '?';
}

static const SmoothGlyph* glyphOf(const SmoothFont& f, uint16_t cp) {
  for (uint16_t i = 0; i < f.count; i++) if (f.glyphs[i].cp == cp) return &f.glyphs[i];
  return cp == '?' ? nullptr : glyphOf(f, '?');
}

static int smoothWidth(const SmoothFont& f, const char* s) {
  int w = 0;
  while (*s) { const SmoothGlyph* g = glyphOf(f, nextCp(s)); if (g) w += g->adv; }
  return w;
}

// Mischt Schrift- und Hintergrundfarbe (RGB888) im Verhältnis a/15
static uint32_t mix15(uint32_t fg, uint32_t bg, int a) {
  uint32_t out = 0;
  for (int sh = 0; sh < 24; sh += 8) {
    const int f = (fg >> sh) & 0xFF, b = (bg >> sh) & 0xFF;
    out |= uint32_t(b + (f - b) * a / 15) << sh;
  }
  return out;
}

// Text ab x, y = Oberkante der Zeile; schneidet bei maxX ab
static void drawSmooth(LGFX_Sprite& g, const SmoothFont& f, const char* s, int x, int y, uint32_t fg, uint32_t bg,
                       int maxX = SCREEN_W) {
  const int base = y + f.ascent;
  while (*s) {
    const SmoothGlyph* gl = glyphOf(f, nextCp(s));
    if (!gl) continue;
    if (x + gl->dx + gl->w > maxX) break;
    for (int r = 0; r < gl->h; r++) {
      for (int c = 0; c < gl->w; c++) {
        const int i = r * gl->w + c;
        const uint8_t v = f.data[gl->off + i / 2];
        const int a = (i & 1) ? (v & 0x0F) : (v >> 4);
        if (a) g.drawPixel(x + gl->dx + c, base + gl->dy + r, a == 15 ? fg : mix15(fg, bg, a));
      }
    }
    x += gl->adv;
  }
}

void Renderer::drawInfo(const char* text) {
  g_.fillScreen(C::BG);
  const SmoothFont& F = RALEWAY_15;
  constexpr int X = 26, LINE = 19;               // Abstand zu den runden Ecken (CORNER_INSET)
  // Wertspalte direkt hinter der längsten Bezeichnung
  int vx = 0;
  for (const char* p = strchr(text, '\n'); p && *p; ) {
    const char* e = strchr(++p, '\n');
    const char* tab = strchr(p, '\t');
    if (tab && (!e || tab < e)) {
      char lab[32];
      snprintf(lab, sizeof(lab), "%.*s", int(tab - p), p);
      vx = vx > smoothWidth(F, lab) ? vx : smoothWidth(F, lab);
    }
    p = e;
  }
  vx += X + 14;
  int y = 12, n = 0;
  const char* p = text;
  char line[64];
  while (*p && y < SCREEN_H - 16) {
    const char* e = strchr(p, '\n');
    const size_t len = e ? size_t(e - p) : strlen(p);
    snprintf(line, sizeof(line), "%.*s", int(len), p);
    char* tab = strchr(line, '\t');
    if (n == 0) {                                // Titel
      drawSmooth(g_, F, line, X, y, C::GREEN, C::BG);
      y += LINE + 6;
    } else if (tab) {
      *tab = 0;
      drawSmooth(g_, F, line, X, y, C::DIM_TEXT, C::BG);
      drawSmooth(g_, F, tab + 1, vx, y, C::VALUE, C::BG, SCREEN_W - X);
      y += LINE;
    } else {
      drawSmooth(g_, F, line, X, y, C::TEXT, C::BG, SCREEN_W - X);
      y += LINE;
    }
    n++;
    p = e ? e + 1 : p + len;
  }
}

void Renderer::drawFrame(const Cpu& cpu, float progress, uint32_t simNow,
                         const ClockTrace& clock, const UiStatus& ui) {
  const CpuState& s = cpu.state();
  g_.fillScreen(C::BG);
  drawClock(s, progress, simNow, clock, ui);
  drawRam(cpu, s, progress);
  drawChip(s, progress);
  drawWires(s, progress);
  drawRegisters(s, progress);
  drawMar(s, progress);
  drawAlu(s, progress);
  drawOut(s, progress);
  drawPacket(s, progress);
  drawPhase(s, progress, ui);
}

// TICK: gelber Puls, der während der Phase abklingt (0 = kein TICK)
static float tickGlow(const CpuState& s, float progress) {
  if (s.phase != Phase::Tick) return 0;
  return 1.0f - (1.0f - TICK_GLOW_MIN) * smooth(progress);
}


// ------------------------------------------------------------------ CLOCK
void Renderer::drawClock(const CpuState& s, float progress, uint32_t simNow,
                         const ClockTrace& clock, const UiStatus& ui) {
  g_.setFont(FONT_S);
  g_.setTextSize(1);
  g_.setTextDatum(textdatum_t::top_left);

  // TICK: CLOCK bekommt einen gelben Kasten
  const float glow = tickGlow(s, progress);
  if (glow > 0) {
    constexpr int PAD = 2, LABEL_W = 5 * FONT_W;   // "CLOCK"
    const uint32_t col = blend(C::BG, C::YELLOW, glow);
    g_.fillRoundRect(CLK_LABEL_X - PAD, CLK_LABEL_Y - PAD - 1, LABEL_W + 2 * PAD - 1, 8 + 2 * PAD + 1,
                     ROW_RADIUS, blend(C::BG, C::YELLOW, 0.25f * glow));
    g_.drawRoundRect(CLK_LABEL_X - PAD, CLK_LABEL_Y - PAD - 1, LABEL_W + 2 * PAD - 1, 8 + 2 * PAD + 1,
                     ROW_RADIUS, col);
    g_.setTextColor(blend(C::TEXT, C::YELLOW, glow));
  } else {
    g_.setTextColor(C::TEXT);
  }
  g_.drawString("CLOCK", CLK_LABEL_X, CLK_LABEL_Y);

  // T-Zustände T1..T6 als kleine Kästchen (beide Modi), der aktuelle leuchtet.
  // Im Reel-Modus leuchtet bei TICK und DECODE keins (gibt es beim SAP-1 nicht).
  {
    g_.setTextDatum(textdatum_t::middle_center);
    for (int t = 1; t <= 6; t++) {
      const int x = TBOX_X0 + (t - 1) * (TBOX_W + TBOX_GAP);
      const bool on = t == s.tState;
      const uint32_t col = on ? phaseColor(s.phase) : blend(C::BG, C::TEXT, C::DIM);
      if (on) g_.fillRoundRect(x, TBOX_Y, TBOX_W, TBOX_H, ROW_RADIUS, col);
      else    g_.drawRoundRect(x, TBOX_Y, TBOX_W, TBOX_H, ROW_RADIUS, col);
      char label[3] = {'T', char('0' + t), 0};
      g_.setTextColor(on ? C::BG : col);
      g_.drawString(label, x + TBOX_W / 2, TBOX_Y + TBOX_H / 2);
    }
    g_.setTextDatum(textdatum_t::top_left);
  }

  // Betriebsart (STEP / PAUSE) rechts oben: dann endet die Welle samt Pfeil links vor dem Schild,
  // sonst verdeckt es genau das "Jetzt"-Ende der Welle
  const char* mode = ui.singleStep ? "STEP" : (ui.paused ? "PAUSE" : nullptr);
  const int waveX1 = mode ? MODE_BOX_X - MODE_BOX_GAP : CLK_WAVE_X1;

  // Die Welle zeigt die letzten Takte; rechts ist "jetzt". Gleicher Zeitmaßstab mit und ohne Schild.
  // Wie im Original immer hellgrün.
  const int waveX0 = CLK_WAVE_X0_SAP;   // Welle beginnt rechts neben "CLOCK"
  const float msPerPx = float(STEP_MS * CLK_VISIBLE_STEPS) / (CLK_WAVE_X1 - CLK_WAVE_X0);
  const int32_t highMs = STEP_MS / 2;

  int prevY = -1;
  for (int x = waveX0; x <= waveX1; x++) {
    const int32_t t = int32_t(simNow) - int32_t((waveX1 - x) * msPerPx);
    bool high = false;
    for (int i = 0; i < clock.count(); i++) {
      const int32_t tick = int32_t(clock.tick(i));
      if (t >= tick && t < tick + highMs) { high = true; break; }
    }
    const int y = high ? CLK_WAVE_HI : CLK_WAVE_LO;
    if (prevY >= 0 && prevY != y) g_.drawFastVLine(x, CLK_WAVE_HI, CLK_WAVE_LO - CLK_WAVE_HI + 1, C::CLOCK_COL);
    g_.drawPixel(x, y, C::CLOCK_COL);
    prevY = y;
  }

  // Kleiner weißer Pfeil unter dem rechten Ende: Hier ("jetzt") entsteht jede
  // steigende Flanke und wird verarbeitet (wie das Flanken-Symbol in Datenblättern)
  {
    const int ax = waveX1, tip = CLK_WAVE_LO + CLK_EDGE_ARROW_GAP;
    g_.fillTriangle(ax, tip, ax - 2, tip + 3, ax + 2, tip + 3, C::VALUE);
  }

  // Betriebsart rechts oben einblenden
  if (mode) {
    constexpr int BOX_W = MODE_BOX_W, BOX_H = 14, BOX_X = MODE_BOX_X;
    g_.fillRoundRect(BOX_X, MODE_BOX_Y, BOX_W, BOX_H, ROW_RADIUS, C::BG);
    g_.drawRoundRect(BOX_X, MODE_BOX_Y, BOX_W, BOX_H, ROW_RADIUS, C::RED);
    g_.setFont(FONT_S);
    g_.setTextDatum(textdatum_t::middle_center);
    g_.setTextColor(C::RED);
    g_.drawString(mode, BOX_X + BOX_W / 2, MODE_BOX_Y + BOX_H / 2);
  }
}

// ------------------------------------------------------------------ RAM
void Renderer::drawRam(const Cpu& cpu, const CpuState& s, float progress) {
  // Adresse unterwegs (PC/IR -> MAR -> RAM): der RAM leuchtet erst bei Ankunft
  const bool addrTransfer = s.transfer == Transfer::PcToMar || s.transfer == Transfer::IrToMar;
  const bool ramActive = (s.active & PART_RAM) && !(addrTransfer && progress < arriveAt(s));
  drawBox(RAM_X, RAM_Y, RAM_W, RAM_H, ramActive, C::RAM_COL);

  g_.setFont(FONT_S);
  g_.setTextSize(1);
  g_.setTextDatum(textdatum_t::top_center);
  g_.setTextColor(labelColor(C::RAM_COL, ramActive));
  g_.drawString("RAM", RAM_X + RAM_W / 2, RAM_TITLE_Y);
  g_.drawFastHLine(RAM_X + 2, RAM_ROW_Y0 - 3, RAM_W - 4, blend(C::BG, C::RAM_COL, C::DIM));

  // Werte bis zur Ankunft des Datenpakets alt, danach neu (STA schreibt in den RAM)
  const float arrive = arriveAt(s);
  const Registers& r = progress >= arrive ? s.regs : s.prev;
  const uint8_t addrNow = r.mar;   // die markierte Zeile folgt dem MAR

  // Angezeigt werden nur die im Programm belegten Zellen. Passen sie nicht
  // alle hinein, scrollt das Fenster zur Zeile des MAR.
  const Program& prog = cpu.program();
  int marRow = 0;
  for (int i = 0; i < prog.count; i++) if (prog.cells[i].addr == addrNow) marRow = i;
  int first = marRow - RAM_ROWS / 2;
  first = max(0, min(first, int(prog.count) - RAM_ROWS));
  const int rowH = prog.count > RAM_ROWS_WIDE ? RAM_ROW_H_TIGHT : RAM_ROW_H;

  g_.setTextDatum(textdatum_t::middle_left);
  for (int i = 0; i < RAM_ROWS && first + i < prog.count; i++) {
    const RamCell& cell = prog.cells[first + i];
    const uint8_t addr  = cell.addr & 0x0F;
    const uint8_t value = r.ram[addr];
    // Adresse klein (Font0), Inhalt in der Pixelschrift – so passt auch "STA 15"
    char adr[2] = {"0123456789ABCDEF"[addr], 0};
    char line[10];
    if (cell.data) {
      snprintf(line, sizeof(line), "=%3u", value);
    } else {
      const Opcode op = Opcode(value >> 4);
      if (hasOperand(op)) snprintf(line, sizeof(line), "%s %u", mnemonic(op), value & 0x0F);
      else                snprintf(line, sizeof(line), "%s", mnemonic(op));
    }

    const int y  = RAM_ROW_Y0 + i * rowH;
    const int cy = y + rowH / 2 - 1;
    const int ry = y;
    const int rh = rowH - 2;
    const uint32_t normal = cell.data ? C::DATA_COL : C::TEXT;

    // Datenzelle wurde gerade beschrieben: kurz aufblitzen
    const float flash = flashAmount(s.prev.ram[addr] != s.regs.ram[addr], progress, arrive, FLASH_LEN);
    // Markierung mit Abstand zum (aktiv doppelten) Rahmen
    if (addr == addrNow && ramActive) {      // RAM wird gerade gelesen/beschrieben
      g_.fillRoundRect(RAM_X + 3, ry, RAM_W - 6, rh, ROW_RADIUS, C::RAM_COL);
      g_.setTextColor(C::BG);
    } else if (flash > 0) {
      g_.fillRoundRect(RAM_X + 3, ry, RAM_W - 6, rh, ROW_RADIUS, blend(C::BG, C::RAM_COL, flash));
      g_.setTextColor(blend(normal, C::BG, flash));
    } else if (addr == addrNow) {            // MAR zeigt hierhin: gelber Rahmen
      g_.drawRoundRect(RAM_X + 3, ry, RAM_W - 6, rh, ROW_RADIUS, blend(C::BG, C::RAM_COL, 0.7f));
      g_.setTextColor(cell.data ? C::DATA_COL : C::VALUE);
    } else {
      g_.setTextColor(normal);
    }
    g_.setFont(FONT_S);
    g_.drawString(adr, RAM_TEXT_X, cy + 1);
    g_.setFont(FONT_S);
    g_.drawString(line, RAM_TEXT_X + RAM_ADDR_W, cy + 1);
  }
}

// ------------------------------------------------------------------ MAR
// Memory Address Register: sitzt auf der ADDR-Leitung zwischen Chip und RAM
void Renderer::drawMar(const CpuState& s, float progress) {
  const bool act = s.active & PART_MAR;
  const float arrive = arriveAt(s);
  const Registers& r = progress >= arrive ? s.regs : s.prev;
  // Der MAR ist so schmal, dass "MAR" sonst am doppelten Rahmen klebt: aktiv nur einfacher Rahmen
  drawBox(MAR_X, MAR_Y, MAR_W, MAR_H, act, C::RAM_COL, false);
  const float flash = flashAmount(s.prev.mar != s.regs.mar, progress, arrive, FLASH_LEN);
  if (flash > 0) fillInner(g_, MAR_X, MAR_Y, MAR_W, MAR_H, blend(blend(C::BG, C::RAM_COL, 0.18f), C::RAM_COL, 0.6f * flash));

  const int cx = MAR_X + MAR_W / 2;
  g_.setFont(FONT_S);
  g_.setTextSize(1);
  g_.setTextDatum(textdatum_t::top_center);
  g_.setTextColor(labelColor(C::RAM_COL, act));
  g_.drawString("MAR", cx, MAR_Y + MAR_LABEL_DY);
  char buf[4];
  snprintf(buf, sizeof(buf), "%02u", r.mar);
  g_.setTextColor(C::VALUE);
  g_.drawString(buf, cx, MAR_Y + MAR_VALUE_DY);
}

// ------------------------------------------------------------------ Chip
void Renderer::drawChip(const CpuState& s, float progress) {
  // TICK: Gehäuse und Pins leuchten gelb auf
  const float glow = tickGlow(s, progress);
  const uint32_t body = blend(C::CHIP, C::YELLOW, glow);
  const uint32_t pin  = blend(C::PIN, C::YELLOW, glow);

  g_.drawRoundRect(CHIP_X, CHIP_Y, CHIP_W, CHIP_H, CHIP_RADIUS, body);
  if (glow > 0) g_.drawRoundRect(CHIP_X + 1, CHIP_Y + 1, CHIP_W - 2, CHIP_H - 2, CHIP_RADIUS - 1, body);
  // Pins rundherum
  for (int x = CHIP_X + PIN_MARGIN; x < CHIP_X + CHIP_W - PIN_MARGIN; x += PIN_PITCH) {
    g_.fillRect(x, CHIP_Y - PIN_LEN, PIN_THICK, PIN_LEN, pin);
    g_.fillRect(x, CHIP_Y + CHIP_H, PIN_THICK, PIN_LEN, pin);
  }
  for (int y = CHIP_Y + PIN_MARGIN; y < CHIP_Y + CHIP_H - PIN_MARGIN; y += PIN_PITCH) {
    g_.fillRect(CHIP_X - PIN_LEN, y, PIN_LEN, PIN_THICK, pin);
    g_.fillRect(CHIP_X + CHIP_W, y, PIN_LEN, PIN_THICK, pin);
  }

  // Beschriftung "CPU" links unten neben dem Gehäuse
  g_.setFont(FONT_S);
  g_.setTextSize(1);
  g_.setTextDatum(textdatum_t::bottom_right);
  g_.setTextColor(C::VALUE);
  g_.drawString("CPU", CPU_LABEL_X, CPU_LABEL_Y);
}

// ------------------------------------------------------------------ Leitungen
void Renderer::drawWires(const CpuState& s, float progress) {
  const uint32_t col = transferColor(s);

  // Grundnetz (ruhend, dünn, dunkles Ocker)
  drawSeg(g_, RAM_R, ROW1_CY, COL_L_X, ROW1_CY, C::BUS_IDLE, false);   // ADDR
  drawSeg(g_, RAM_R, ROW2_CY, COL_L_X, ROW2_CY, C::BUS_IDLE, false);   // DATA
  drawSeg(g_, BUS_X, BUS_Y0, BUS_X, BUS_Y1, C::BUS_IDLE, false);       // interner Bus
  drawSeg(g_, COL_LR, ROW1_CY, COL_R_X, ROW1_CY, C::BUS_IDLE, false);  // PC - Bus - A
  drawSeg(g_, COL_LR, ROW2_CY, ALU_X0, ROW2_CY, C::BUS_IDLE, false);   // IR - Bus - ALU
  drawSeg(g_, COL_LR, ROW3_CY, COL_R_X, ROW3_CY, C::BUS_IDLE, false);  // CU - Bus - B
  drawSeg(g_, COL_RR, ROW1_CY, OUT_X, ROW1_CY, C::BUS_IDLE, false);    // A -> OUT
  drawSeg(g_, ALU_IN_X, ROW1_Y + ROW1_H, ALU_IN_X, aluEdgeY(ALU_IN_X, true), C::BUS_IDLE, false);
  drawSeg(g_, ALU_IN_X, ROW3_Y, ALU_IN_X, aluEdgeY(ALU_IN_X, false), C::BUS_IDLE, false);
  drawSeg(g_, COL_L_X, IR_MAR_Y, MAR_LANE_X, IR_MAR_Y, C::BUS_IDLE, false);      // IR -> MAR
  drawSeg(g_, MAR_LANE_X, IR_MAR_Y, MAR_LANE_X, ROW1_CY, C::BUS_IDLE, false);

  // Beschriftung der externen Busse
  g_.setFont(FONT_S);
  g_.setTextSize(1);
  g_.setTextDatum(textdatum_t::bottom_center);
  const int labelX = (RAM_R + CHIP_X) / 2;
  const bool addrActive = s.transfer == Transfer::PcToMar || s.transfer == Transfer::IrToMar;
  g_.setTextColor(addrActive ? col : C::BUS_LABEL);
  g_.drawString("ADDR", labelX, MAR_Y - 1);   // über dem MAR-Kasten
  const bool dataActive = s.transfer == Transfer::RamToIr || s.transfer == Transfer::AToRam ||
                          s.transfer == Transfer::RamToB;
  g_.setTextColor(dataActive ? col : C::BUS_LABEL);
  g_.drawString("DATA", labelX, ROW2_CY - 3);

  // ADD: beide ALU-Eingänge leuchten
  if (s.transfer == Transfer::AluToA) {
    drawSeg(g_, ALU_IN_X, ROW1_Y + ROW1_H, ALU_IN_X, aluEdgeY(ALU_IN_X, true), col, true);
    drawSeg(g_, ALU_IN_X, ROW3_Y, ALU_IN_X, aluEdgeY(ALU_IN_X, false), col, true);
  }

  // Aktive Leitung: ganzer Weg schwach, vom Datenpaket zurückgelegter Teil hell
  const Path path = pathFor(s.transfer);
  if (path.n) {
    const float start = packetStart(s);
    const float f = smooth((progress - start) / (PACKET_END - start));
    drawPathPart(g_, path, 1.0f, blend(C::BG, col, 0.35f), true);
    drawPathPart(g_, path, f, col, true);
  }
}

// ------------------------------------------------------------------ Register
// Zeichnet ein Register mit Beschriftung (Identitätsfarbe) und großem weißem Wert
static void drawRegister(LGFX_Sprite& g, const char* label, int x, int y, int w, int h,
                         const char* valueText, uint32_t identity, bool active, float flash) {
  const uint32_t boxBg = active ? blend(C::BG, identity, 0.18f) : C::BG;
  const uint32_t bg    = blend(boxBg, identity, 0.6f * flash);
  if (flash > 0) fillInner(g, x, y, w, h, bg);
  g.setFont(FONT_S);
  g.setTextSize(1);
  g.setTextDatum(textdatum_t::top_left);
  g.setTextColor(labelColor(identity, active));
  g.drawString(label, x + LABEL_DX, y + LABEL_DY);

  seg7Draw(g, valueText, x + w - 5, y + h / 2 + 1, REG_SEG_H, Seg7Align::Right, C::VALUE, bg);
}

void Renderer::drawRegisters(const CpuState& s, float progress) {
  const float arrive = arriveAt(s);
  const bool after = progress >= arrive;
  const Registers& r = after ? s.regs : s.prev;
  char buf[12];

  // PC
  bool act = s.active & PART_PC;
  drawBox(COL_L_X, ROW1_Y, COL_L_W, ROW1_H, act, C::PC_COL);
  snprintf(buf, sizeof(buf), "%02u", r.pc);
  drawRegister(g_, "PC", COL_L_X, ROW1_Y, COL_L_W, ROW1_H, buf, C::PC_COL, act,
               flashAmount(s.prev.pc != s.regs.pc, progress, arrive, FLASH_LEN));

  // JUMP: kleines Schild über dem PC (wie im Original)
  if (s.phase == Phase::Jump) {
    g_.setFont(FONT_S);
    const int W = g_.textWidth("JUMP") + 4, H = 9;
    const int cx = COL_L_X + COL_L_W / 2;
    g_.fillRoundRect(cx - W / 2, ROW1_Y - H / 2 - 1, W, H, 2, C::BG);
    g_.setTextDatum(textdatum_t::middle_center);
    g_.setTextColor(C::PC_COL);
    g_.drawString("JUMP", cx, ROW1_Y - 1);
  }

  // A
  act = s.active & PART_A;
  drawBox(COL_R_X, ROW1_Y, COL_R_W, ROW1_H, act, C::REG_COL);
  snprintf(buf, sizeof(buf), "%u", r.a);
  drawRegister(g_, "A", COL_R_X, ROW1_Y, COL_R_W, ROW1_H, buf, C::REG_COL, act,
               flashAmount(s.prev.a != s.regs.a, progress, arrive, FLASH_LEN));

  // B
  act = s.active & PART_B;
  drawBox(COL_R_X, ROW3_Y, COL_R_W, ROW3_H, act, C::REG_COL);
  snprintf(buf, sizeof(buf), "%u", r.b);
  drawRegister(g_, "B", COL_R_X, ROW3_Y, COL_R_W, ROW3_H, buf, C::REG_COL, act,
               flashAmount(s.prev.b != s.regs.b, progress, arrive, FLASH_LEN));

  // IR: Mnemonic weiß + Binärcode gelb
  act = s.active & PART_IR;
  drawBox(COL_L_X, ROW2_Y, COL_L_W, ROW2_H, act, C::IR_COL);
  const float irFlash = flashAmount(s.prev.ir != s.regs.ir, progress, arrive, FLASH_LEN);
  if (irFlash > 0) {
    fillInner(g_, COL_L_X, ROW2_Y, COL_L_W, ROW2_H,
              blend(blend(C::BG, C::IR_COL, 0.18f), C::IR_COL, 0.6f * irFlash));
  }
  // FETCH: das IR ist leer, bis der neue Befehl ankommt (wie im Original)
  const bool irEmpty = s.transfer == Transfer::RamToIr && !after;
  const Opcode op = Opcode(r.ir >> 4);
  const uint8_t operand = r.ir & 0x0F;
  if (hasOperand(op)) snprintf(buf, sizeof(buf), "%s %u", mnemonic(op), operand);
  else                snprintf(buf, sizeof(buf), "%s", mnemonic(op));
  if (irEmpty) buf[0] = 0;
  const int irCx = COL_L_X + COL_L_W / 2;
  g_.setFont(FONT_S);
  g_.setTextSize(1);
  g_.setTextDatum(textdatum_t::top_left);
  g_.setTextColor(labelColor(C::IR_COL, act));
  g_.drawString("IR", COL_L_X + LABEL_DX, ROW2_Y + LABEL_DY);
  g_.setFont(FONT_S);
  g_.setTextDatum(textdatum_t::top_center);
  g_.setTextColor(C::VALUE);
  g_.drawString(buf, irCx, ROW2_Y + 13);
  // Binärcode "0011 0000": Opcode (obere 4 Bit) gelb, Operand heller
  if (!irEmpty) {
    formatBinary(r.ir, buf);   // "0011 0000"
    buf[4] = 0;
    const uint32_t opCol = act ? C::IR_BITS : blend(C::BG, C::IR_BITS, 0.8f);
    const uint32_t argCol = blend(opCol, C::VALUE, 0.55f);
    const int x0 = irCx - 9 * FONT_W / 2;
    g_.setFont(FONT_S);
    g_.setTextDatum(textdatum_t::top_left);
    g_.setTextColor(opCol);
    g_.drawString(buf, x0, ROW2_Y + 25);
    g_.setTextColor(argCol);
    g_.drawString(buf + 5, x0 + 5 * FONT_W, ROW2_Y + 25);
    g_.setTextDatum(textdatum_t::top_center);
  }

  // CONTROL UNIT
  act = s.active & PART_CU;
  drawBox(COL_L_X, ROW3_Y, COL_L_W, ROW3_H, act, C::CU_COL);
  const int cuCx = COL_L_X + COL_L_W / 2;
  g_.setTextColor(labelColor(C::CU_COL, act));
  if (s.showOp) {
    // DECODE / EXECUTE: Die CU zeigt, welche Operation sie gerade steuert.
    // Beschriftung dann kurz "CU" oben links wie bei PC, IR, A und B
    // ("CTRL UNIT" wäre so breit wie der Kasten und stieße an den Rahmen).
    g_.setTextDatum(textdatum_t::top_left);
    g_.drawString("CU", COL_L_X + LABEL_DX, ROW3_Y + LABEL_DY);
    g_.setTextDatum(textdatum_t::top_center);
    g_.setTextColor(C::YELLOW);   // wie im Original gelb
    // Wie im Original wird die Operation Zeichen für Zeichen "getippt", sobald
    // sie erscheint (Reel: DECODE, SAP-1: T4). Links bündig an der Stelle des
    // fertigen, zentrierten Texts, damit nichts verrutscht.
    const bool typing = s.phase == Phase::Decode || (s.mode == CpuMode::Sap1 && s.tState == 4);
    const int len = strlen(s.op);
    int shown = len;
    if (typing) shown = int(clamp01(progress / CU_TYPE_END) * len + 0.5f);
    char part[sizeof(s.op)];
    memcpy(part, s.op, shown);
    part[shown] = 0;
    const int x0 = cuCx - g_.textWidth(s.op) / 2;   // Breite je Zeichen verschieden (M, W)
    g_.setTextDatum(textdatum_t::top_left);
    g_.drawString(part, x0, ROW3_Y + CU_OP_Y);
    // Schreibmarke während des Tippens
    if (typing && shown < len) {
      g_.fillRect(x0 + g_.textWidth(part), ROW3_Y + CU_OP_Y + 7, FONT_W - 1, 1, C::YELLOW);
    }
    g_.setTextDatum(textdatum_t::top_center);
  } else {
    g_.drawString("CONTROL", cuCx, ROW3_Y + CU_IDLE1_Y);
    g_.drawString("UNIT", cuCx, ROW3_Y + CU_IDLE2_Y);
  }
}

// ------------------------------------------------------------------ ALU
void Renderer::drawAlu(const CpuState& s, float progress) {
  const bool act = s.active & PART_ALU;
  const uint32_t col = act ? C::ALU_COL : blend(C::BG, C::ALU_COL, C::DIM);

  // Umriss: Spitze links, Kerbe rechts (das "V" des ALU-Symbols)
  const int notchTop = ROW2_CY - ALU_NOTCH_HALF, notchBot = ROW2_CY + ALU_NOTCH_HALF;
  const int notchX = ALU_X1 - ALU_NOTCH_DEPTH;
  const Pt pts[] = {
      {ALU_X0, ALU_TIP_Y0}, {ALU_X1, ROW2_Y}, {ALU_X1, notchTop}, {notchX, ROW2_CY},
      {ALU_X1, notchBot}, {ALU_X1, ROW2_Y + ROW2_H}, {ALU_X0, ALU_TIP_Y1}};
  constexpr int N = sizeof(pts) / sizeof(pts[0]);

  if (act) {   // Füllung in Dreiecken (Form ist wegen der Kerbe nicht konvex)
    const uint32_t fill = blend(C::BG, C::ALU_COL, 0.22f);
    g_.fillTriangle(pts[0].x, pts[0].y, pts[1].x, pts[1].y, pts[2].x, pts[2].y, fill);
    g_.fillTriangle(pts[0].x, pts[0].y, pts[2].x, pts[2].y, pts[3].x, pts[3].y, fill);
    g_.fillTriangle(pts[0].x, pts[0].y, pts[3].x, pts[3].y, pts[6].x, pts[6].y, fill);
    g_.fillTriangle(pts[6].x, pts[6].y, pts[3].x, pts[3].y, pts[4].x, pts[4].y, fill);
    g_.fillTriangle(pts[6].x, pts[6].y, pts[4].x, pts[4].y, pts[5].x, pts[5].y, fill);
  }
  for (int i = 0; i < N; i++) {
    const Pt& a = pts[i];
    const Pt& b = pts[(i + 1) % N];
    g_.drawLine(a.x, a.y, b.x, b.y, col);
    if (act) g_.drawLine(a.x + 1, a.y, b.x + 1, b.y, blend(blend(C::BG, C::ALU_COL, 0.22f), col, BOX_GLOW_INNER));
  }

  g_.setFont(FONT_S);
  g_.setTextSize(1);
  g_.setTextDatum(textdatum_t::middle_center);
  // ADD/SUB: sobald die Operanden da sind, rechnet die ALU – großes "+" bzw. "-" statt "ALU"
  const bool adding = s.transfer == Transfer::AluToA && progress >= ADD_PLUS_AT;
  if (adding) {
    // Selbst gezeichnet: das "+" der C64-Schrift hat ungleich dicke Balken
    const int cx = (ALU_X0 + notchX) / 2 + 1, cy = ROW2_CY;
    g_.fillRect(cx - ALU_PLUS_ARM, cy - ALU_PLUS_HALF, 2 * ALU_PLUS_ARM + 1, 2 * ALU_PLUS_HALF + 1, C::VALUE);
    if (!s.subtract) g_.fillRect(cx - ALU_PLUS_HALF, cy - ALU_PLUS_ARM, 2 * ALU_PLUS_HALF + 1, 2 * ALU_PLUS_ARM + 1, C::VALUE);
  } else {
    g_.setTextColor(labelColor(C::ALU_COL, act));
    g_.drawString("ALU", (ALU_X0 + notchX) / 2 + 1, ROW2_CY);
  }
}

// ------------------------------------------------------------------ OUT
void Renderer::drawOut(const CpuState& s, float progress) {
  const bool act = s.active & PART_OUT;
  const float arrive = arriveAt(s);
  const uint8_t value = progress >= arrive ? s.regs.out : s.prev.out;
  const bool changed = s.transfer == Transfer::AToOut;   // auch gleicher Wert pulsiert
  const float pulse = flashAmount(changed, progress, arrive, OUT_PULSE_LEN);

  drawBox(OUT_X, OUT_Y, OUT_W, OUT_H, act, C::OUT_COL);
  // Neuer Wert: Kasten hell gelb hinterlegt, dann abklingen; dazu leuchtender Rand
  const uint32_t boxBg = act ? blend(C::BG, C::OUT_COL, 0.18f) : C::BG;
  const uint32_t fill  = blend(boxBg, C::OUT_COL, 0.85f * pulse);
  if (pulse > 0) {
    fillInner(g_, OUT_X, OUT_Y, OUT_W, OUT_H, fill);
    for (int i = 1; i <= 3; i++) {
      g_.drawRoundRect(OUT_X - i, OUT_Y - i, OUT_W + 2 * i, OUT_H + 2 * i, BOX_RADIUS + i,
                       blend(C::BG, C::OUT_COL, pulse * (1.0f - i / 4.0f)));
    }
  }
  // Auf hellem Grund wird die Schrift dunkel, damit sie lesbar bleibt
  const uint32_t fg = blend(C::OUT_COL, C::BG, pulse);

  g_.setFont(FONT_S);
  g_.setTextSize(1);
  g_.setTextDatum(textdatum_t::top_center);
  g_.setTextColor(fg);
  g_.drawString("OUT", OUT_X + OUT_W / 2, OUT_TITLE_Y);
  g_.drawFastHLine(OUT_X + 3, OUT_TITLE_Y + 11, OUT_W - 6, blend(blend(C::BG, C::OUT_COL, C::DIM), C::BG, pulse));

  char buf[12];
  snprintf(buf, sizeof(buf), "%u", value);
  seg7Draw(g_, buf, OUT_X + OUT_W / 2, OUT_NUM_CY, OUT_SEG_H, Seg7Align::Center, fg, fill);

  formatBinary(value, buf);
  g_.setFont(FONT_S);
  g_.setTextSize(1);
  g_.setTextDatum(textdatum_t::top_center);
  g_.setTextColor(blend(C::DIM_TEXT, C::BG, pulse));
  g_.drawString(buf, OUT_X + OUT_W / 2, OUT_BIN_Y);
}

// ------------------------------------------------------------------ Datenpaket
// Ein Datenpaket bei Anteil t (0..1, linear in der Zeit) seines Wegs; blendet ein und aus
static void drawPacketAt(LGFX_Sprite& g_, const Path& path, float t, const char* label, uint32_t col) {
  const float alpha = packetAlpha(t);
  if (alpha <= 0) return;
  constexpr int PAD = 2, BOX_H = 11;
  g_.setFont(FONT_S);
  g_.setTextSize(1);
  const int w = g_.textWidth(label) + 2 * PAD;
  int x, y;
  pointOnPath(path, smooth(t), x, y);
  g_.fillRoundRect(x - w / 2, y - BOX_H / 2, w, BOX_H, 2, blend(C::BG, col, alpha));
  g_.setTextDatum(textdatum_t::middle_center);
  g_.setTextColor(C::BG);
  g_.drawString(label, x, y + 1);
}

void Renderer::drawPacket(const CpuState& s, float progress) {
  char label[8];

  // ADD: erst laufen A und B in die ALU
  if (s.transfer == Transfer::AluToA && progress >= ADD_IN_START && progress < ADD_IN_END) {
    const float t = (progress - ADD_IN_START) / (ADD_IN_END - ADD_IN_START);
    const uint32_t col = phaseColor(s.phase);
    snprintf(label, sizeof(label), "%u", s.prev.a);
    drawPacketAt(g_, {P_A_ALU, 2}, t, label, col);
    snprintf(label, sizeof(label), "%u", s.prev.b);
    drawPacketAt(g_, {P_B_ALU, 2}, t, label, col);
  }

  const Path path = pathFor(s.transfer);
  const float start = packetStart(s);
  if (!path.n || progress < start || progress >= PACKET_END) return;
  // Das Ergebnis der ALU läuft grün (Farbe der ALU) wie im Original
  const uint32_t col = s.transfer == Transfer::AluToA ? C::ALU_COL : transferColor(s);
  const float t = (progress - start) / (PACKET_END - start);

  if (s.transfer == Transfer::PcToMar || s.transfer == Transfer::IrToMar)
                                            snprintf(label, sizeof(label), "%02u", s.value);
  else if (s.transfer == Transfer::RamToIr) snprintf(label, sizeof(label), "%s", mnemonic(Opcode(s.value >> 4)));
  else                                      snprintf(label, sizeof(label), "%u", s.value);
  drawPacketAt(g_, path, t, label, col);
}

// ------------------------------------------------------------------ Phase
void Renderer::drawPhase(const CpuState& s, float progress, const UiStatus& ui) {
  const uint32_t col = phaseColor(s.phase);
  g_.drawFastHLine(0, BOTTOM_LINE_Y, SCREEN_W, blend(C::BG, C::TEXT, 0.2f));

  g_.setFont(FONT_L);
  g_.setTextSize(1);
  g_.setTextDatum(textdatum_t::top_left);

  // Phasenwechsel: altes Wort verblasst, das neue wird heller – beide an
  // derselben Stelle, damit das Wort nicht verrutscht
  const uint32_t elapsed = uint32_t(progress * STEP_MS);
  if (elapsed < PHASE_FADE_MS && s.prevPhase != s.phase) {
    const float k = float(elapsed) / PHASE_FADE_MS;   // 0 -> 1
    g_.setTextColor(blend(C::BG, phaseColor(s.prevPhase), 0.75f * (1.0f - k)));
    g_.drawString(phaseName(s.prevPhase), PHASE_X, PHASE_Y);
    g_.setTextColor(blend(C::BG, col, 0.5f + 0.5f * k));
    g_.drawString(phaseName(s.phase), PHASE_X, PHASE_Y);
  } else {
    g_.setTextColor(col);
    g_.drawString(phaseName(s.phase), PHASE_X, PHASE_Y);
  }

  // Erklärzeile blendet ein (ruhiger und besser lesbar als Tippen), gleiche
  // große Schrift wie das Phasenwort: 5x8 war auf dem echten Display zu klein
  g_.setTextColor(blend(C::BG, C::TEXT, smooth(progress / INFO_FADE_END)));
  g_.drawString(s.text, INFO_X, INFO_Y);

  // Programmnummer unten rechts: blendet synchron zum Phasenwort von der alten
  // zur neuen Phasenfarbe (gleiche Farbe wie die LED)
  char no[5];
  snprintf(no, sizeof(no), "P%u", ui.program);
  g_.setTextDatum(textdatum_t::top_right);
  g_.setTextColor(blend(phaseColor(s.prevPhase), col, float(elapsed) / PHASE_FADE_MS));
  g_.drawString(no, PROG_NO_X, PHASE_Y);
}
