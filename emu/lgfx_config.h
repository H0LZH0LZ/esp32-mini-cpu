// Browser-Emulation: Ersatz für LovyanGFX (nur was mini_cpu benutzt).
//
// Ersetzt beim Bauen (emu/build.sh) mini_cpu/lgfx_config.h. Die Zeichen-
// algorithmen (Linie, Dreieck, runde Rechtecke, Bitmap-Schrift) sind aus
// LovyanGFX 1.3.1 übernommen, damit das Bild pixelgleich zum Display ist.
// LovyanGFX: (c) lovyan03, FreeBSD-Lizenz – siehe emu/LICENSE.LovyanGFX.txt.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"

#ifndef PROGMEM
#define PROGMEM
#endif
// Schriften im Format von LovyanGFX/Adafruit GFXfont (Bits je Zeichen fortlaufend,
// höchstes Bit zuerst, eigener Vorschub je Zeichen) – so nutzt die Emulation
// dieselben Daten wie die Firmware (mini_cpu/spleen_fonts.h).
namespace lgfx {
struct IFont {};
struct GFXglyph {
  uint32_t bitmapOffset;
  uint8_t  width, height;
  uint8_t  xAdvance;
  int8_t   xOffset, yOffset;
};
struct GFXfont : IFont {
  uint8_t*  bitmap;
  GFXglyph* glyph;
  uint16_t  first, last;
  uint8_t   yAdvance;
  int8_t    above = 0;   // größte Höhe über der Grundlinie (wie getDefaultMetric)
  uint8_t   height = 0;  // Gesamthöhe aller Zeichen
  GFXfont(uint8_t* bm, GFXglyph* gl, uint16_t f, uint16_t l, uint8_t ya)
      : bitmap(bm), glyph(gl), first(f), last(l), yAdvance(ya) {
    int below = 0;
    for (int c = 0; c <= last - first; c++) {
      const int ab = -glyph[c].yOffset, bb = glyph[c].height - ab;
      if (ab > above) above = int8_t(ab);
      if (bb > below) below = bb;
    }
    height = uint8_t(above + below);
  }
  const GFXglyph* get(uint16_t c) const { return (c < first || c > last) ? nullptr : &glyph[c - first]; }
};
}  // namespace lgfx

enum textdatum_t : uint8_t {
  top_left = 0, top_center = 1, top_right = 2,
  middle_left = 4, middle_center = 5, middle_right = 6,
  bottom_left = 8, bottom_center = 9, bottom_right = 10,
  baseline_left = 16, baseline_center = 17, baseline_right = 18,
};

static constexpr int EMU_W = 320, EMU_H = 172;   // Querformat (Rotation 1)

class LGFX {
public:
  void init() {}
  void setRotation(uint8_t) {}
  void setBrightness(uint8_t) {}
  int32_t width() const { return EMU_W; }
  int32_t height() const { return EMU_H; }
};

class LGFX_Sprite {
public:
  explicit LGFX_Sprite(LGFX* = nullptr) {}

  void setColorDepth(int) {}
  bool createSprite(int32_t w, int32_t h) {
    free(buf_);
    w_ = w; h_ = h;
    buf_ = static_cast<uint16_t*>(calloc(size_t(w) * h, 2));
    clipR_ = w - 1; clipB_ = h - 1;
    return buf_ != nullptr;
  }
  void pushSprite(int32_t, int32_t) {}   // Bild holt sich der Browser selbst
  int32_t width() const { return w_; }
  int32_t height() const { return h_; }
  void* getBuffer() const { return buf_; }
  const uint16_t* pixels() const { return buf_; }

  // Farben kommen als RGB888, gespeichert wird wie im Sprite als RGB565
  static uint16_t to565(uint32_t c) {
    return uint16_t(((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F));
  }

  // ---- Text ---------------------------------------------------------------
  void setFont(const lgfx::GFXfont* f) { font_ = f; }
  void setTextSize(float s) { size_ = s; }
  void setTextDatum(textdatum_t d) { datum_ = d; }
  void setTextColor(uint32_t fg) { fore_ = back_ = fg; }
  void setTextColor(uint32_t fg, uint32_t bg) { fore_ = fg; back_ = bg; }

  // Textbreite wie LovyanGFX text_width (Summe der Vorschübe)
  int32_t textWidth(const char* str) const {
    const int32_t sx = int32_t(65536 * size_);
    int32_t left = 0, right = 0;
    for (const char* p = str; *p; p++) {
      if (uint8_t(*p) < 0x20) continue;
      const lgfx::GFXglyph* g = font_->get(uint8_t(*p));
      if (!g) g = font_->get(0x20);
      const int32_t adv = (g->xAdvance * sx) >> 16, xo = (g->xOffset * sx) >> 16;
      const int32_t wd = ((g->width * sx) >> 16) + xo;
      right = left + (adv > wd ? adv : wd);
      left += adv;
    }
    return right;
  }

  int32_t drawString(const char* str, int32_t x, int32_t y) {
    const int32_t sx = int32_t(65536 * size_);
    const int32_t sy = sx;
    const int32_t cwidth  = textWidth(str);
    const int32_t cheight = (font_->height * sy) >> 16;

    if (datum_ & middle_left)        y -= cheight >> 1;
    else if (datum_ & bottom_left)   y -= cheight;
    else if (datum_ & baseline_left) y -= (font_->above * sy) >> 16;
    if (datum_ & top_center)         x -= cwidth >> 1;
    else if (datum_ & top_right)     x -= cwidth;

    int32_t sum = 0;
    for (const char* p = str; *p; p++) {
      if (uint8_t(*p) < 0x20) continue;
      sum += drawChar(x + sum, y, uint8_t(*p), sx, sy);
    }
    return sum;
  }

  // ---- Grafik -------------------------------------------------------------
  void fillScreen(uint32_t c) { fillRect(0, 0, w_, h_, c); }
  void drawPixel(int32_t x, int32_t y, uint32_t c) { fillRect(x, y, 1, 1, c); }

  void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c) {
    if (adjustAbs(x, w) || adjustAbs(y, h)) return;
    col_ = to565(c);
    writeFillRect(x, y, w, h);
  }
  void drawFastHLine(int32_t x, int32_t y, int32_t w, uint32_t c) {
    adjustAbs(x, w); col_ = to565(c); writeFillRect(x, y, w, 1);
  }
  void drawFastVLine(int32_t x, int32_t y, int32_t h, uint32_t c) {
    adjustAbs(y, h); col_ = to565(c); writeFillRect(x, y, 1, h);
  }

  void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t c) {
    col_ = to565(c);
    line(x0, y0, x1, y1);
  }

  void drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t c) {
    if (adjustAbs(x, w) || adjustAbs(y, h)) return;
    col_ = to565(c);
    w--; h--;
    int32_t len = (r << 1) + 1;
    const int32_t y1 = y + h - r, y0 = y + r;
    hv(x, y0 + 1, 1, h - len);
    hv(x + w, y0 + 1, 1, h - len);
    const int32_t x1 = x + w - r, x0 = x + r;
    hv(x0 + 1, y, w - len, 1);
    hv(x0 + 1, y + h, w - len, 1);
    int32_t f = 1 - r, ddF_y = -(r << 1), ddF_x = 1;
    len = 0;
    for (int32_t i = 0; i <= r; i++) {
      len++;
      if (f >= 0) {
        hv(x0 - i, y0 - r, len, 1);
        hv(x0 - i, y1 + r, len, 1);
        hv(x1 + i - len + 1, y1 + r, len, 1);
        hv(x1 + i - len + 1, y0 - r, len, 1);
        hv(x1 + r, y1 + i - len + 1, 1, len);
        hv(x0 - r, y1 + i - len + 1, 1, len);
        hv(x1 + r, y0 - i, 1, len);
        hv(x0 - r, y0 - i, 1, len);
        len = 0;
        r--;
        ddF_y += 2;
        f += ddF_y;
      }
      ddF_x += 2;
      f += ddF_x;
    }
  }

  void fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t c) {
    if (adjustAbs(x, w) || adjustAbs(y, h)) return;
    col_ = to565(c);
    const int32_t y2 = y + r, y1 = y + h - r - 1;
    int32_t ddF_y = -(r << 1);
    const int32_t delta = w + ddF_y;
    writeFillRect(x, y2, w, h + ddF_y);
    const int32_t x0 = x + r;
    int32_t f = 1 - r, ddF_x = 1, len = 0;
    for (int32_t i = 0; i <= r; i++) {
      len++;
      if (f >= 0) {
        writeFillRect(x0 - r, y2 - i, (r << 1) + delta, len);
        writeFillRect(x0 - r, y1 + i - len + 1, (r << 1) + delta, len);
        if (i == r) break;
        len = 0;
        hv(x0 - i, y1 + r, (i << 1) + delta, 1);
        ddF_y += 2;
        f += ddF_y;
        hv(x0 - i, y2 - r, (i << 1) + delta, 1);
        r--;
      }
      ddF_x += 2;
      f += ddF_x;
    }
  }

  void fillTriangle(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                    uint32_t c) {
    col_ = to565(c);
    int32_t a, b;
    if (y0 > y1) { swap(y0, y1); swap(x0, x1); }
    if (y1 > y2) { swap(y2, y1); swap(x2, x1); }
    if (y0 > y1) { swap(y0, y1); swap(x0, x1); }
    if (y0 == y2) {
      a = b = x0;
      if (x1 < a) a = x1; else if (x1 > b) b = x1;
      if (x2 < a) a = x2; else if (x2 > b) b = x2;
      hline(a, y0, b - a + 1);
      return;
    }
    if ((x1 - x0) * (y2 - y0) == (x2 - x0) * (y1 - y0)) { line(x0, y0, x2, y2); return; }

    int32_t dy1 = y1 - y0, dy2 = y2 - y0;
    const bool change = ((x1 - x0) * dy2 > (x2 - x0) * dy1);
    int32_t dx1 = abs(x1 - x0), dx2 = abs(x2 - x0);
    int32_t xstep1 = x1 < x0 ? -1 : 1, xstep2 = x2 < x0 ? -1 : 1;
    a = b = x0;
    if (change) { swap(dx1, dx2); swap(dy1, dy2); swap(xstep1, xstep2); }
    int32_t err1 = (imax(dx1, dy1) >> 1) + (xstep1 < 0 ? imin(dx1, dy1) : dx1);
    int32_t err2 = (imax(dx2, dy2) >> 1) + (xstep2 > 0 ? imin(dx2, dy2) : dx2);
    if (y0 != y1) {
      do {
        err1 -= dx1;
        while (err1 < 0) { err1 += dy1; a += xstep1; }
        err2 -= dx2;
        while (err2 < 0) { err2 += dy2; b += xstep2; }
        hline(a, y0, b - a + 1);
      } while (++y0 < y1);
    }
    if (change) {
      b = x1;
      xstep2 = x2 < x1 ? -1 : 1;
      dx2 = abs(x2 - x1);
      dy2 = y2 - y1;
      err2 = (imax(dx2, dy2) >> 1) + (xstep2 > 0 ? imin(dx2, dy2) : dx2);
    } else {
      a = x1;
      dx1 = abs(x2 - x1);
      dy1 = y2 - y1;
      xstep1 = x2 < x1 ? -1 : 1;
      err1 = (imax(dx1, dy1) >> 1) + (xstep1 < 0 ? imin(dx1, dy1) : dx1);
    }
    do {
      err1 -= dx1;
      while (err1 < 0) { err1 += dy1; if ((a += xstep1) == x2) break; }
      err2 -= dx2;
      while (err2 < 0) { err2 += dy2; if ((b += xstep2) == x2) break; }
      hline(a, y0, b - a + 1);
    } while (++y0 <= y2);
  }

private:
  template <typename T> static void swap(T& a, T& b) { T t = a; a = b; b = t; }
  static int32_t imax(int32_t a, int32_t b) { return a > b ? a : b; }
  static int32_t imin(int32_t a, int32_t b) { return a < b ? a : b; }
  static bool adjustAbs(int32_t& x, int32_t& w) { if (w < 0) { x += w; w = -w; } return !w; }

  // Rechteck in der aktuellen Farbe, auf den Sprite beschnitten
  void writeFillRect(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (w <= 0 || h <= 0 || !buf_) return;
    int32_t x1 = x + w, y1 = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > w_) x1 = w_;
    if (y1 > h_) y1 = h_;
    for (int32_t yy = y; yy < y1; yy++) {
      uint16_t* row = buf_ + size_t(yy) * w_;
      for (int32_t xx = x; xx < x1; xx++) row[xx] = col_;
    }
  }
  void hv(int32_t x, int32_t y, int32_t w, int32_t h) { writeFillRect(x, y, w, h); }
  void hline(int32_t x, int32_t y, int32_t w) { adjustAbs(x, w); writeFillRect(x, y, w, 1); }

  void line(int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    const bool steep = abs(y1 - y0) > abs(x1 - x0);
    int32_t xstart = 0, ystart = 0, xend = clipR_, yend = clipB_;
    if (steep) { swap(xstart, ystart); swap(xend, yend); swap(x0, y0); swap(x1, y1); }
    if (x0 > x1) { swap(x0, x1); swap(y0, y1); }
    if (x0 > xend || x1 < xstart) return;
    if (imax(y0, y1) < ystart || imin(y0, y1) > yend) return;
    xend = imin(x1, xend);
    const int32_t dy = abs(y1 - y0), ystep = (y1 > y0) ? 1 : -1, dx = x1 - x0;
    int32_t err = dx >> 1;
    while (x0 < xstart || y0 < ystart || y0 > yend) {
      err -= dy;
      if (err < 0) { err += dx; y0 += ystep; }
      if (++x0 > xend) return;
    }
    int32_t xs = x0, dlen = 0;
    if (ystep < 0) swap(ystart, yend);
    yend += ystep;
    do {
      ++dlen;
      if ((err -= dy) < 0) {
        if (steep) writeFillRect(y0, xs, 1, dlen); else writeFillRect(xs, y0, dlen, 1);
        err += dx;
        xs = x0 + 1; dlen = 0; y0 += ystep;
        if (y0 == yend) break;
      }
    } while (++x0 <= xend);
    if (dlen) { if (steep) writeFillRect(y0, xs, 1, dlen); else writeFillRect(xs, y0, dlen, 1); }
  }

  // Zeichen wie LovyanGFX GFXfont::drawChar (ohne Hintergrund). y ist die Oberkante
  // der Textzeile; die Zeichen liegen relativ zur Grundlinie (above).
  int32_t drawChar(int32_t x, int32_t y, uint16_t c, int32_t sx, int32_t sy) {
    const lgfx::GFXglyph* g = font_->get(c);
    if (!g) { g = font_->get(0x20); return g ? (g->xAdvance * sx) >> 16 : 0; }
    const int32_t adv = (g->xAdvance * sx) >> 16;
    x += (g->xOffset * sx) >> 16;
    const int32_t yoffset = font_->above + g->yOffset;
    const uint8_t* bm = font_->bitmap + g->bitmapOffset;
    col_ = to565(fore_);
    int bit = 0;
    for (int row = 0; row < g->height; row++) {
      const int32_t y0 = ((row + yoffset) * sy) >> 16, y1 = ((row + 1 + yoffset) * sy) >> 16;
      for (int col = 0; col < g->width; col++, bit++) {
        if (bm[bit >> 3] & (0x80 >> (bit & 7))) {
          const int32_t x0 = (col * sx) >> 16, x1 = ((col + 1) * sx) >> 16;
          writeFillRect(x + x0, y + y0, x1 - x0, y1 - y0);
        }
      }
    }
    return adv;
  }

  uint16_t* buf_ = nullptr;
  int32_t w_ = 0, h_ = 0, clipR_ = 0, clipB_ = 0;
  uint16_t col_ = 0;
  const lgfx::GFXfont* font_ = nullptr;
  float size_ = 1;
  textdatum_t datum_ = top_left;
  uint32_t fore_ = 0xFFFFFF, back_ = 0xFFFFFF;
};
