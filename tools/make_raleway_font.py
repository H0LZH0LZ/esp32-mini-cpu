#!/usr/bin/env python3
"""Erzeugt mini_cpu/raleway_font.h: Raleway geglättet (4 Bit Graustufen) für den WLAN-Infoschirm.

    pip install fonttools brotli pillow
    python3 tools/make_raleway_font.py

Quelle ist dieselbe Schrift wie auf den Webseiten (web/font.woff2, Raleway variabel,
SIL OFL 1.1, Lizenz in mini_cpu/LICENSE.Raleway). Daraus wird eine feste Strichstärke
erzeugt (mit gleich hohen Ziffern, OpenType "lnum") und jedes Zeichen einzeln gerastert.

Format (eigenes, kein LovyanGFX-Format, damit die Browser-Emulation nichts nachbauen muss):
je Zeichen Unicode-Nummer, Bitmap-Größe, Versatz zur Grundlinie und Vorschub; die Bitmap
zeilenweise, zwei Pixel je Byte (oberes Halbbyte zuerst), 0 = Hintergrund, 15 = Schriftfarbe.
Gezeichnet wird in render.cpp (drawSmooth) durch Mischen mit der bekannten Hintergrundfarbe.
Zeichen 32..126 und äöüÄÖÜß°.
"""
import io
import os

from fontTools.ttLib import TTFont
from fontTools.varLib import instancer
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "web", "font.woff2")
OUT = os.path.join(ROOT, "mini_cpu", "raleway_font.h")

FONTS = [("RALEWAY_15", 15, 600)]   # Name, Pixelgröße, Strichstärke
CHARS = [chr(c) for c in range(32, 127)] + list("äöüÄÖÜß°")


def ttf(weight):
    f = TTFont(SRC)
    f.flavor = None
    inst = instancer.instantiateVariableFont(f, {"wght": weight})
    # Gleich hohe Ziffern (OpenType "lnum") statt der Mediävalziffern: besser lesbar in Adressen
    lnum = {}
    gsub = inst["GSUB"].table
    for fr in gsub.FeatureList.FeatureRecord:
        if fr.FeatureTag == "lnum":
            for li in fr.Feature.LookupListIndex:
                for st in gsub.LookupList.Lookup[li].SubTable:
                    st = getattr(st, "ExtSubTable", st)
                    lnum.update(getattr(st, "mapping", {}) or {})
    for t in inst["cmap"].tables:
        for cp, gname in list(t.cmap.items()):
            if gname in lnum:
                t.cmap[cp] = lnum[gname]
    buf = io.BytesIO()
    inst.save(buf)
    buf.seek(0)
    return buf


def build(name, size, weight):
    font = ImageFont.truetype(ttf(weight), size)
    ascent, descent = font.getmetrics()
    glyphs, data = [], []
    for ch in CHARS:
        adv = round(font.getlength(ch))
        img = Image.new("L", (size * 3, size * 3), 0)
        ImageDraw.Draw(img).text((size, size * 2), ch, font=font, fill=255, anchor="ls")
        box = img.getbbox()
        if not box:
            glyphs.append((ord(ch), 0, 0, 0, 0, adv, len(data)))
            continue
        x0, y0, x1, y1 = box
        w, h = x1 - x0, y1 - y0
        px = [round(img.getpixel((x, y)) * 15 / 255) for y in range(y0, y1) for x in range(x0, x1)]
        if len(px) % 2:
            px.append(0)
        off = len(data)
        data += [(px[i] << 4) | px[i + 1] for i in range(0, len(px), 2)]
        glyphs.append((ord(ch), w, h, x0 - size, y0 - size * 2, adv, off))
    lines = [f"// {name}: Raleway {weight}, {size} px – erzeugt von tools/make_raleway_font.py, nicht von Hand ändern",
             f"static const uint8_t {name}_DATA[] = {{"]
    for i in range(0, len(data), 24):
        lines.append("  " + ", ".join(f"0x{b:02X}" for b in data[i:i + 24]) + ",")
    lines.append("};")
    lines.append(f"static const SmoothGlyph {name}_GLYPHS[] = {{")
    for g in glyphs:
        lines.append("  {%d, %d, %d, %d, %d, %d, %d}," % g)
    lines.append("};")
    lines.append(f"static const SmoothFont {name} = {{{name}_DATA, {name}_GLYPHS, {len(glyphs)}, {ascent}, {ascent + descent}}};")
    return "\n".join(lines), len(data) + len(glyphs) * 10


def main():
    parts, total = [], 0
    for args in FONTS:
        text, n = build(*args)
        parts.append(text)
        total += n
    head = """// Raleway (SIL OFL 1.1, Lizenz: LICENSE.Raleway), geglättet mit 4 Bit je Pixel.
// Erzeugt von tools/make_raleway_font.py aus web/font.woff2 – nicht von Hand ändern.
#pragma once
#include <stdint.h>

struct SmoothGlyph {
  uint16_t cp;        // Unicode-Nummer
  uint8_t  w, h;      // Bitmap-Größe
  int8_t   dx, dy;    // Versatz vom Stift zur linken oberen Ecke (dy relativ zur Grundlinie)
  uint8_t  adv;       // Vorschub
  uint32_t off;       // Beginn in DATA (zwei Pixel je Byte)
};

struct SmoothFont {
  const uint8_t*     data;
  const SmoothGlyph* glyphs;
  uint16_t           count;
  uint8_t            ascent, height;
};
"""
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write(head + "\n" + "\n\n".join(parts) + "\n")
    print(f"{OUT}: {total} Bytes")


if __name__ == "__main__":
    main()
