#!/usr/bin/env python3
"""Baut die Weboberfläche auf dem ESP (mini_cpu/web_page.h) aus web/esp/index.html.

    python3 tools/make_esp_page.py              # mini_cpu/web_page.h neu schreiben
    python3 tools/make_esp_page.py --check      # nur prüfen, ob web_page.h aktuell ist (CI)
    python3 tools/make_esp_page.py --demo DIR   # zusätzlich die Demo für die Projektseite nach DIR (site/demo)
    python3 tools/make_esp_page.py --wasm FILE  # Emulation von dort statt aus web/emu/mini_cpu.wasm

Vorher die Browser-Emulation bauen (bash emu/build.sh): web/emu/mini_cpu.wasm kommt gepackt mit in die
Firmware und zeichnet auf der Seite das Live-Bild (folgt dem Board, siehe screen in web/esp/index.html).

Füllt die Platzhalter in web/esp/index.html:
  <!--LESSONS-->    Lektionen der Programm-Kapitel 6–9 aus web/index.html (ohne mitlaufendes
                    Display und ohne Play-Knöpfe – auf dem Board läuft das echte Display)
  /*LESSONS_JS*/    web/lessons.js (welche Lektion zu welchem Schritt gehört)
  <!--DEMO-->       nur in der Demo: web/esp/demo.js (Browser-Emulation statt Board)
  <!--DEMOKEYS-->   nur in der Demo: Tasten BOOT und KEY unter dem Live-Bild
Die Seite und die Emulation werden mit gzip gepackt; die Schrift (web/font.woff2) kommt unverändert dazu.
"""
import gzip
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "mini_cpu" / "web_page.h"
WASM = ROOT / "web" / "emu" / "mini_cpu.wasm"
DEMOKEYS = """<div id="demo"><p><span data-l="de">Demo: Hier antwortet die Browser-Emulation statt des Boards. Die Tasten stehen für die Tasten am Board – dreimal kurz BOOT oder einmal KEY zeigt den WLAN-Infoschirm.</span><span data-l="en">Demo: the browser emulation answers instead of the board. The buttons stand for the buttons on the board – three short presses on BOOT or one on KEY show the Wi-Fi info screen.</span></p>
 <div id="keys"><button type="button" class="btn">BOOT<small><span data-l="de">kurz · doppelt · lang · dreifach</span><span data-l="en">short · double · long · triple</span></small></button><button type="button" class="btn">KEY<small><span data-l="de">WLAN-Infoschirm</span><span data-l="en">Wi-Fi info screen</span></small></button></div></div>"""


def lessons():
    s = (ROOT / "web" / "index.html").read_text(encoding="utf-8")
    parts = []
    for prog in range(1, 5):
        a = s.index(f'<h2 id="kap{prog + 5}"')
        a = s.index('<section class="doc steps">', a) + len('<section class="doc steps">')
        b = s.index("</section></div>", a)
        t = s[a:b]
        t = re.sub(r'<div class="lab"[^>]*>.*?</div>\s*</div>', "", t, flags=re.S)          # mitlaufendes Display
        t = re.sub(r'\s*<button[^>]*class="try"[^>]*>.*?</button>', "", t, flags=re.S)   # Play-Knöpfe
        t = re.sub(r'<p class="small">.*?</p>', "", t, flags=re.S)                         # Hinweis zu den Play-Knöpfen
        assert "emumirror" not in t and 'class="try"' not in t
        parts.append(f'<div class="lset" data-p="{prog}" hidden>{t.strip()}</div>')
    return "\n".join(parts)


def page(demo):
    s = (ROOT / "web" / "esp" / "index.html").read_text(encoding="utf-8")
    js = (ROOT / "web" / "lessons.js").read_text(encoding="utf-8")
    for ph in ("<!--LESSONS-->", "/*LESSONS_JS*/", "<!--DEMO-->", "<!--DEMOKEYS-->"):
        assert s.count(ph) == 1, ph
    s = s.replace("<!--LESSONS-->", lessons()).replace("/*LESSONS_JS*/", js)
    if demo:
        s = s.replace("<!--DEMO-->", '<script src="demo.js"></script>').replace("url(font.woff2)", "url(../font.woff2)")
        s = s.replace("<!--DEMOKEYS-->", DEMOKEYS)
    else:
        s = s.replace("<!--DEMO-->", "").replace("<!--DEMOKEYS-->", "")
    s = re.sub(r"<!--(?!\[).*?-->", "", s, flags=re.S)   # Kommentare im HTML
    s = re.sub(r"\n\s+", "\n", s)                         # Einrückung (in <pre> gibt es keine)
    return s


def c_array(name, data):
    rows = [", ".join(f"0x{b:02x}" for b in data[i:i + 16]) for i in range(0, len(data), 16)]
    return (f"static const uint8_t {name}[] PROGMEM = {{\n  " + ",\n  ".join(rows) + "\n};\n"
            f"static constexpr size_t {name}_LEN = sizeof({name});\n")


def header():
    html = page(False).encode("utf-8")
    gz = gzip.compress(html, 9, mtime=0)
    font = (ROOT / "web" / "font.woff2").read_bytes()
    if not WASM.exists():
        sys.exit("web/emu/mini_cpu.wasm fehlt: erst bash emu/build.sh ausführen")
    wasm = WASM.read_bytes()
    wgz = gzip.compress(wasm, 9, mtime=0)
    return ("// Weboberfläche auf dem ESP – ERZEUGT von tools/make_esp_page.py aus web/esp/index.html,\n"
            "// web/index.html (Lektionen), web/lessons.js, web/font.woff2 und der Browser-Emulation\n"
            "// (web/emu/mini_cpu.wasm, Live-Bild). Nicht von Hand ändern.\n"
            f"// Seite: {len(html)} Bytes, gzip {len(gz)} Bytes; Emulation {len(wasm)} Bytes, gzip {len(wgz)} Bytes;\n"
            f"// Schrift Raleway (SIL OFL 1.1): {len(font)} Bytes\n"
            "#pragma once\n#include <stdint.h>\n#include <stddef.h>\n#include <pgmspace.h>\n\n"
            + c_array("WEB_INDEX_GZ", gz) + "\n" + c_array("WEB_EMU_GZ", wgz) + "\n" + c_array("WEB_FONT", font))


def arrays(h):
    """Seite und Emulation (entpackt) und Schrift aus einem erzeugten web_page.h."""
    out = []
    for name in ("WEB_INDEX_GZ", "WEB_EMU_GZ", "WEB_FONT"):
        m = re.search(name + r"\[\] PROGMEM = \{(.*?)\};", h, re.S)
        out.append(bytes(int(x, 16) for x in re.findall(r"0x([0-9a-f]{2})", m.group(1))) if m else b"")
    return gzip.decompress(out[0]), gzip.decompress(out[1]) if out[1] else b"", out[2]


def main():
    global WASM
    args = sys.argv[1:]
    if "--wasm" in args:                       # Emulation aus einem anderen Build-Ordner (tools/build_web.sh)
        WASM = Path(args[args.index("--wasm") + 1])
    h = header()
    if "--check" in args:
        # Inhalt vergleichen, nicht die gepackten Bytes: gzip packt je nach zlib-Version anders
        if not OUT.exists() or arrays(OUT.read_text(encoding="utf-8")) != arrays(h):
            sys.exit("mini_cpu/web_page.h ist veraltet: python3 tools/make_esp_page.py ausführen und mitcommitten")
        print("web_page.h ist aktuell")
    else:
        OUT.write_text(h, encoding="utf-8", newline="\n")
        print(f"{OUT.relative_to(ROOT)}: {h.splitlines()[3][3:]}")
    if "--demo" in args:
        d = Path(args[args.index("--demo") + 1])
        d.mkdir(parents=True, exist_ok=True)
        (d / "index.html").write_text(page(True), encoding="utf-8", newline="\n")
        # Versionsnummer wie auf der Projektseite (VERSION aus build_web.sh, sonst tools/version.py)
        ver = os.environ.get("VERSION") or subprocess.run([sys.executable, str(ROOT / "tools" / "version.py")],
                                                           capture_output=True, text=True).stdout.strip()
        js = (ROOT / "web" / "esp" / "demo.js").read_text(encoding="utf-8")
        (d / "demo.js").write_text(js.replace("__VERSION__", ver), encoding="utf-8", newline="\n")
        print(f"Demo: {d}/index.html")


if __name__ == "__main__":
    main()
