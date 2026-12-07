#!/usr/bin/env python3
"""Erzeugt docs/mini_cpu.gif aus der Browser-Emulation – ohne Board, ohne Zusatzpakete.

    python tools/emu_gif.py                     # öffnet den Browser, speichert, beendet sich
    python tools/emu_gif.py --seconds 20 --keys 4   # 20 s vom Reel-Programm

Die Emulation ist der unveränderte Firmware-Code (siehe emu/). tools/emu_gif.html
rechnet ihn im Browser mit fester Schrittweite durch, baut das GIF, liest es zur
Gegenprobe wieder ein und schickt es hierher zurück.

mini_cpu.wasm: web/emu/ (aus emu/build.sh), sonst von der veröffentlichten Webseite.
Standarddauer 33 s = 66 Phasen ohne Startbildschirm, OUT zählt dabei 1, 2, 4.
"""
import argparse
import http.server
import pathlib
import sys
import threading
import urllib.parse
import urllib.request
import webbrowser

ROOT = pathlib.Path(__file__).resolve().parent.parent
WASM_LOCAL = ROOT / "web" / "emu" / "mini_cpu.wasm"
WASM_URL = "https://h0lzh0lz.github.io/esp32-mini-cpu/emu/mini_cpu.wasm"

ap = argparse.ArgumentParser(description="GIF aus der Browser-Emulation")
ap.add_argument("--out", type=pathlib.Path, default=ROOT / "docs" / "mini_cpu.gif")
ap.add_argument("--seconds", type=float, default=33)
ap.add_argument("--fps", type=float, default=20, help="GIF zählt in 1/100 s: 10, 20, 25 oder 50")
ap.add_argument("--scale", type=int, default=2)
ap.add_argument("--keys", default="", help="Serial-Befehle vor dem Start, z. B. 2 oder M")
ap.add_argument("--splash", action="store_true", help="mit Startbildschirm (2 s)")
ap.add_argument("--port", type=int, default=8766)
ap.add_argument("--no-open", action="store_true", help="Browser nicht selbst öffnen")
args = ap.parse_args()

if WASM_LOCAL.exists():
    wasm = WASM_LOCAL.read_bytes()
    print(f"Emulation: {WASM_LOCAL}")
else:
    with urllib.request.urlopen(WASM_URL, timeout=30) as r:
        wasm = r.read()
    print(f"Emulation: {WASM_URL}")
files = {
    "/": ("text/html; charset=utf-8", (ROOT / "tools" / "emu_gif.html").read_bytes()),
    "/mini_cpu.wasm": ("application/wasm", wasm),
}
ORIGIN = f"http://localhost:{args.port}"


class Handler(http.server.BaseHTTPRequestHandler):
    def reply(self, code, ctype="text/plain", body=b""):
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        hit = files.get(urllib.parse.urlsplit(self.path).path)
        self.reply(200, *hit) if hit else self.reply(404)

    def do_POST(self):
        # nur die eigene Seite darf speichern
        if self.path != "/save" or self.headers.get("Origin") != ORIGIN:
            return self.reply(403)
        data = self.rfile.read(int(self.headers["Content-Length"]))
        if not data.startswith(b"GIF89a"):
            return self.reply(400)
        args.out.write_bytes(data)
        print(f"{args.out}: {urllib.parse.unquote(self.headers.get('X-Info', ''))}")
        self.reply(200)
        threading.Thread(target=server.shutdown).start()

    def log_message(self, *a):
        pass


server = http.server.ThreadingHTTPServer(("127.0.0.1", args.port), Handler)
query = urllib.parse.urlencode({"fps": args.fps, "seconds": args.seconds, "scale": args.scale, "keys": args.keys,
                               "splash": int(args.splash)})
url = f"{ORIGIN}/?{query}"
print(f"Seite: {url}")
sys.stdout.flush()
if not args.no_open:
    webbrowser.open(url)
server.serve_forever()
