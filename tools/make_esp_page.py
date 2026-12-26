#!/usr/bin/env python3
"""Baut die Weboberfläche auf dem ESP (mini_cpu/web_page.h) aus web/esp/index.html.

    python3 tools/make_esp_page.py              # mini_cpu/web_page.h neu schreiben
    python3 tools/make_esp_page.py --check      # nur prüfen, ob web_page.h aktuell ist (CI)
    python3 tools/make_esp_page.py --demo DIR   # zusätzlich die Vorschau für die Projektseite nach DIR

Füllt die Platzhalter in web/esp/index.html:
  <!--LESSONS-->    Lektionen der Programm-Kapitel 6–9 aus web/index.html (ohne mitlaufendes
                    Display und ohne Play-Knöpfe – auf dem Board läuft das echte Display)
  /*LESSONS_JS*/    web/lessons.js (welche Lektion zu welchem Schritt gehört)
  <!--DEMO-->       nur in der Vorschau: web/esp/demo.js (Browser-Emulation statt Board)
Die Seite wird mit gzip gepackt; die Schrift (web/font.woff2) kommt unverändert dazu.
"""
import gzip
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "mini_cpu" / "web_page.h"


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
    for ph in ("<!--LESSONS-->", "/*LESSONS_JS*/", "<!--DEMO-->"):
        assert s.count(ph) == 1, ph
    s = s.replace("<!--LESSONS-->", lessons()).replace("/*LESSONS_JS*/", js)
    if demo:
        s = s.replace("<!--DEMO-->", '<script src="demo.js"></script>').replace("url(font.woff2)", "url(../font.woff2)")
    else:
        s = s.replace("<!--DEMO-->", "")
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
    return ("// Weboberfläche auf dem ESP – ERZEUGT von tools/make_esp_page.py aus web/esp/index.html,\n"
            "// web/index.html (Lektionen), web/lessons.js und web/font.woff2. Nicht von Hand ändern.\n"
            f"// Seite: {len(html)} Bytes, gzip {len(gz)} Bytes; Schrift Raleway (SIL OFL 1.1): {len(font)} Bytes\n"
            "#pragma once\n#include <stdint.h>\n#include <stddef.h>\n#include <pgmspace.h>\n\n"
            + c_array("WEB_INDEX_GZ", gz) + "\n" + c_array("WEB_FONT", font))


def arrays(h):
    """Seite (entpackt) und Schrift aus einem erzeugten web_page.h."""
    out = []
    for name in ("WEB_INDEX_GZ", "WEB_FONT"):
        body = re.search(name + r"\[\] PROGMEM = \{(.*?)\};", h, re.S).group(1)
        out.append(bytes(int(x, 16) for x in re.findall(r"0x([0-9a-f]{2})", body)))
    return gzip.decompress(out[0]), out[1]


def main():
    args = sys.argv[1:]
    h = header()
    if "--check" in args:
        # Inhalt vergleichen, nicht die gepackten Bytes: gzip packt je nach zlib-Version anders
        if not OUT.exists() or arrays(OUT.read_text(encoding="utf-8")) != arrays(h):
            sys.exit("mini_cpu/web_page.h ist veraltet: python3 tools/make_esp_page.py ausführen und mitcommitten")
        print("web_page.h ist aktuell")
    else:
        OUT.write_text(h, encoding="utf-8", newline="\n")
        print(f"{OUT.relative_to(ROOT)}: {h.splitlines()[2][3:]}")
    if "--demo" in args:
        d = Path(args[args.index("--demo") + 1])
        d.mkdir(parents=True, exist_ok=True)
        (d / "index.html").write_text(page(True), encoding="utf-8", newline="\n")
        shutil.copy(ROOT / "web" / "esp" / "demo.js", d / "demo.js")
        print(f"Vorschau: {d}/index.html")


if __name__ == "__main__":
    main()
