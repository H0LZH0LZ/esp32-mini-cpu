#!/usr/bin/env python3
"""Erzeugt mini_cpu/spleen_fonts.h aus den Spleen-BDF-Schriften (5x8 und 8x16).

    python3 tools/make_spleen_font.py [ordner_mit_bdf]

Ohne Ordner werden spleen-5x8.bdf und spleen-8x16.bdf von GitHub geladen
(https://github.com/fcambus/spleen, BSD-2-Clause).

Format: Adafruit-GFX-Schrift (LovyanGFX `GFXfont`) mit voller Zeichenzelle je
Zeichen (Bitmap breite x hoehe, Bits fortlaufend, höchstes Bit zuerst) und eigenem
Vorschub je Zeichen – so können "M" und "W" breiter sein und trotzdem einen
Abstand zum nächsten Zeichen haben. Zeichen 32..126.
Die Browser-Emulation (emu/lgfx_config.h) liest dasselbe Format.
"""
import os
import re
import sys
import urllib.request

URL = "https://raw.githubusercontent.com/fcambus/spleen/master/{}"
FIRST, LAST = 32, 126

# Eigene Anpassungen an Spleen 5x8: In 4 px Breite fehlt "M" und "W" die
# Mittelspitze, sie sehen aus wie ein "H" mit Balken. Hier 5 px breit, dazu
# 1 px Abstand zum nächsten Zeichen (Vorschub 6 statt 5).
OVERRIDES_5X8 = {
    "M": [".....", "#...#", "##.##", "#.#.#", "#...#", "#...#", "#...#", "....."],
    "W": [".....", "#...#", "#...#", "#...#", "#.#.#", "##.##", "#...#", "....."],
}


def load(name, folder):
    if folder:
        return open(os.path.join(folder, name), encoding="latin1").read()
    with urllib.request.urlopen(URL.format(name)) as r:
        return r.read().decode("latin1")


def convert(bdf, overrides=None):
    W, H, X0, Y0 = map(int, re.search(r"FONTBOUNDINGBOX (\S+) (\S+) (\S+) (\S+)", bdf).groups())
    ascent = H + Y0
    glyphs = {}
    pattern = r"ENCODING (\d+).*?BBX (\S+) (\S+) (\S+) (\S+)\nBITMAP\n(.*?)ENDCHAR"
    for m in re.finditer(pattern, bdf, re.S):
        enc = int(m.group(1))
        if not FIRST <= enc <= LAST:
            continue
        bw, bh, bx, by = map(int, m.group(2, 3, 4, 5))
        rows = [[0] * W for _ in range(H)]
        top = ascent - (by + bh)
        for r, hexrow in enumerate(m.group(6).split()):
            v, nbits = int(hexrow, 16), len(hexrow) * 4
            for x in range(bw):
                px, py = bx - X0 + x, top + r
                if (v >> (nbits - 1 - x)) & 1 and 0 <= px < W and 0 <= py < H:
                    rows[py][px] = 1
        glyphs[enc] = rows
    for ch, rows in (overrides or {}).items():
        glyphs[ord(ch)] = [[1 if c == "#" else 0 for c in r] for r in rows]
    return W, H, ascent, {c: glyphs.get(c, [[0] * W for _ in range(H)]) for c in range(FIRST, LAST + 1)}


def c_array(name, data, per_line=16):
    lines = []
    for i in range(0, len(data), per_line):
        lines.append("  " + ", ".join(f"0x{b:02X}" for b in data[i:i + per_line]) + ",")
    return f"static const uint8_t {name}[] PROGMEM = {{\n" + "\n".join(lines) + "\n};\n"


def main():
    folder = sys.argv[1] if len(sys.argv) > 1 else None
    out = ["""// Spleen-Pixelschrift für Display und Browser-Emulation – ERZEUGT von
// tools/make_spleen_font.py, nicht von Hand ändern ("M" und "W" in 5x8 angepasst).
//
// Spleen (https://github.com/fcambus/spleen)
// Copyright (c) 2018-2026, Frederic Cambus. All rights reserved.
// BSD-2-Clause: Redistribution and use in source and binary forms, with or
// without modification, are permitted provided that the following conditions
// are met: (1) Redistributions of source code must retain the above copyright
// notice, this list of conditions and the following disclaimer. (2)
// Redistributions in binary form must reproduce the above copyright notice,
// this list of conditions and the following disclaimer in the documentation
// and/or other materials provided with the distribution. THIS SOFTWARE IS
// PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS
// OR IMPLIED WARRANTIES ARE DISCLAIMED (vollständiger Text: LICENSE.Spleen).
#pragma once
#include "lgfx_config.h"

"""]
    objs = []
    for fname, base, oname, wide in (("spleen-5x8.bdf", "spleen5x8", "SPLEEN_5X8", {"M": 6, "W": 6}),
                                     ("spleen-8x16.bdf", "spleen8x16", "SPLEEN_8X16", {})):
        W, H, asc, glyphs = convert(load(fname, folder), OVERRIDES_5X8 if fname == "spleen-5x8.bdf" else None)
        bits, glyph_rows = [], []
        for c in range(FIRST, LAST + 1):
            offset = len(bits) // 8
            for row in glyphs[c]:
                bits.extend(row)
            while len(bits) % 8:
                bits.append(0)
            adv = wide.get(chr(c), W)
            glyph_rows.append(f"  {{{offset:5d}, {W}, {H}, {adv}, 0, {-asc}}},   // '{chr(c)}'" if chr(c) not in "\\'" else
                              f"  {{{offset:5d}, {W}, {H}, {adv}, 0, {-asc}}},")
        data = [int("".join(map(str, bits[i:i + 8])), 2) for i in range(0, len(bits), 8)]
        out.append(f"\n// {fname}: {W} x {H}, Grundlinie {asc}" +
                   (f", breiter Vorschub: {', '.join(f'{k}={v}' for k, v in wide.items())}" if wide else "") +
                   "\n" + c_array(base + "_bitmap", data) +
                   f"static const lgfx::GFXglyph {base}_glyphs[] PROGMEM = {{\n" + "\n".join(glyph_rows) + "\n};\n")
        objs.append(f"static const lgfx::GFXfont {oname}((uint8_t*){base}_bitmap, (lgfx::GFXglyph*){base}_glyphs, "
                    f"{FIRST}, {LAST}, {H});")
    out.append("\n" + "\n".join(objs) + "\n")
    path = os.path.join(os.path.dirname(__file__), "..", "mini_cpu", "spleen_fonts.h")
    open(path, "w").write("".join(out))
    print("geschrieben:", os.path.normpath(path))


if __name__ == "__main__":
    main()
