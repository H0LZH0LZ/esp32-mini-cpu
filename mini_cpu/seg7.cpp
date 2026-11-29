#include "seg7.h"
#include "layout.h"
#include <string.h>

// Proportionen relativ zur Ziffernhöhe
static constexpr float SEG7_WIDTH   = 0.60f;   // Ziffernbreite
static constexpr int   SEG7_THICK_DIV = 8;     // Segmentdicke = h / 8 (mind. 3 px)
static constexpr int   SEG7_GAP     = 1;       // Fuge zwischen den Segmenten
static constexpr float SEG7_GHOST   = 0.06f;   // Helligkeit unbeleuchteter Segmente

// Segment-Bits:  a = oben, b = rechts oben, c = rechts unten, d = unten,
//                e = links unten, f = links oben, g = Mitte
enum : uint8_t { SA = 1, SB = 2, SC = 4, SD = 8, SE = 16, SF = 32, SG = 64 };
static constexpr uint8_t DIGIT_SEGMENTS[10] = {
  SA | SB | SC | SD | SE | SF,        // 0
  SB | SC,                            // 1
  SA | SB | SG | SE | SD,             // 2
  SA | SB | SG | SC | SD,             // 3
  SF | SG | SB | SC,                  // 4
  SA | SF | SG | SC | SD,             // 5
  SA | SF | SG | SE | SC | SD,        // 6
  SA | SB | SC,                       // 7
  SA | SB | SC | SD | SE | SF | SG,   // 8
  SA | SB | SC | SD | SF | SG,        // 9
};

static int digitW(int h) { return int(h * SEG7_WIDTH + 0.5f); }
static int spacing(int h) { return h / 8 < 2 ? 2 : h / 8; }
static int halfThick(int h) { const int t = h / SEG7_THICK_DIV; return t < 3 ? 1 : t / 2; }  // Dicke = 2*hh+1

// Mischt Farbe c mit Anteil k in den Hintergrund bg (für die schwach
// durchschimmernden Segmente – auf hellem Grund würden sie sonst dunkel)
static uint32_t ghost(uint32_t bg, uint32_t c, float k) {
  auto ch = [&](int s) {
    const int a = (bg >> s) & 0xFF, b = (c >> s) & 0xFF;
    return uint32_t(a + (b - a) * k) & 0xFF;
  };
  return (ch(16) << 16) | (ch(8) << 8) | ch(0);
}

// Waagrechtes Segment als Sechseck von x0 bis x1 auf Höhe yc
static void hSeg(LGFX_Sprite& g, int x0, int x1, int yc, int hh, uint32_t col) {
  g.fillRect(x0 + hh, yc - hh, x1 - x0 - 2 * hh + 1, 2 * hh + 1, col);
  g.fillTriangle(x0, yc, x0 + hh, yc - hh, x0 + hh, yc + hh, col);
  g.fillTriangle(x1, yc, x1 - hh, yc - hh, x1 - hh, yc + hh, col);
}

// Senkrechtes Segment als Sechseck von y0 bis y1 bei xc
static void vSeg(LGFX_Sprite& g, int xc, int y0, int y1, int hh, uint32_t col) {
  g.fillRect(xc - hh, y0 + hh, 2 * hh + 1, y1 - y0 - 2 * hh + 1, col);
  g.fillTriangle(xc, y0, xc - hh, y0 + hh, xc + hh, y0 + hh, col);
  g.fillTriangle(xc, y1, xc - hh, y1 - hh, xc + hh, y1 - hh, col);
}

static void drawDigit(LGFX_Sprite& g, int x, int y, int h, uint8_t segs, uint32_t on, uint32_t bg) {
  const int w  = digitW(h);
  const int hh = halfThick(h);
  const uint32_t off = ghost(bg, on, SEG7_GHOST);

  // Mittellinien der Segmente
  const int L = x + hh, R = x + w - 1 - hh;
  const int T = y + hh, B = y + h - 1 - hh, M = y + (h - 1) / 2;
  const int G = SEG7_GAP;       // Abstand der Segmentspitzen von den Ecken

  auto pick = [&](uint8_t bit) { return (segs & bit) ? on : off; };
  hSeg(g, L + G, R - G, T, hh, pick(SA));
  hSeg(g, L + G, R - G, M, hh, pick(SG));
  hSeg(g, L + G, R - G, B, hh, pick(SD));
  vSeg(g, L, T + G, M - G, hh, pick(SF));
  vSeg(g, R, T + G, M - G, hh, pick(SB));
  vSeg(g, L, M + G, B - G, hh, pick(SE));
  vSeg(g, R, M + G, B - G, hh, pick(SC));
}

int seg7Width(const char* digits, int h) {
  const int n = strlen(digits);
  return n ? n * digitW(h) + (n - 1) * spacing(h) : 0;
}

void seg7Draw(LGFX_Sprite& g, const char* digits, int x, int cy, int h,
              Seg7Align align, uint32_t color, uint32_t bg) {
  const int total = seg7Width(digits, h);
  if (align == Seg7Align::Center) x -= total / 2;
  if (align == Seg7Align::Right)  x -= total;
  const int y = cy - h / 2;

  for (const char* p = digits; *p; p++) {
    if (*p >= '0' && *p <= '9') drawDigit(g, x, y, h, DIGIT_SEGMENTS[*p - '0'], color, bg);
    x += digitW(h) + spacing(h);
  }
}
