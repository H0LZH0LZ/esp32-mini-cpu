#!/usr/bin/env bash
# Baut mini_cpu für ESP32-C6, ESP32-S3 und das LILYGO T-Display-S3 und stellt die Web-Flasher-Seite
# (ESP Web Tools, Browser-Emulation aus emu/) im Ordner site/ zusammen. Läuft in GitHub Actions und lokal
# (Git Bash).
#
#   bash tools/build_web.sh [ausgabeordner]
#
# Umgebungsvariablen:
#   ARDUINO_CLI   Pfad zu arduino-cli (Standard: arduino-cli aus dem PATH)
#   BUILD_PREFIX  Präfix der Build-Ordner (Standard: build/). Lokal z. B.
#                 "$TEMP/", dann werden die Builds von tools/flash.ps1 mitbenutzt.
#   VERSION       Version für Firmware, Manifest und Seite (Standard: automatisch gezählt, tools/version.py)
#
# Flash-Offsets (wie beim Arduino-Upload): Bootloader 0x0, Partitionen 0x8000,
# boot_app0 0xe000, App 0x10000 – siehe web/manifest.json (Waveshare, Auswahl nach Chip)
# und web/manifest-tdisplay-s3.json (eigener Knopf: gleicher Chip wie der Waveshare-S3).
# Die FQBNs müssen zu tools/board_common.ps1 passen.
set -euo pipefail
cd "$(dirname "$0")/.."

CLI="${ARDUINO_CLI:-arduino-cli}"
OUT="${1:-site}"
PREFIX="${BUILD_PREFIX:-build/}"
VERSION="${VERSION:-$(python3 tools/version.py)}"

declare -A FQBN=(
  [esp32c6]="esp32:esp32:esp32c6:CDCOnBoot=cdc,PartitionScheme=huge_app"
  [esp32s3]="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
  [tdisplays3]="esp32:esp32:lilygo_t_display_s3:USBMode=hwcdc,CDCOnBoot=cdc,PartitionScheme=app3M_fat9M_16MB"
)

# boot_app0.bin liegt im installierten ESP32-Core
DATA="$("$CLI" config get directories.data | tr -d '\r')"
if command -v cygpath >/dev/null 2>&1; then DATA="$(cygpath -u "$DATA")"; fi
BOOT_APP0="$(ls "$DATA"/packages/esp32/hardware/esp32/*/tools/partitions/boot_app0.bin | sort | tail -n 1)"

rm -rf "$OUT"
mkdir -p "$OUT"
for chip in esp32c6 esp32s3 tdisplays3; do
  build="${PREFIX}build_mini_cpu_${chip}"
  echo "=== $chip -> $build"
  "$CLI" compile --fqbn "${FQBN[$chip]}" --build-property "compiler.cpp.extra_flags=-DBUILD_VERSION=$VERSION" --build-path "$build" mini_cpu
  dst="$OUT/firmware/$chip"
  mkdir -p "$dst"
  cp "$build/mini_cpu.ino.bootloader.bin" "$dst/bootloader.bin"
  cp "$build/mini_cpu.ino.partitions.bin" "$dst/partitions.bin"
  cp "$BOOT_APP0"                         "$dst/boot_app0.bin"
  cp "$build/mini_cpu.ino.bin"            "$dst/mini_cpu.bin"
done

cp web/font.woff2 web/font-OFL.txt docs/mini_cpu.gif docs/Schnellstart.pdf docs/Quick-start.pdf "$OUT/"
sed "s/__VERSION__/$VERSION/" web/index.html > "$OUT/index.html"
cp -r web/ewt "$OUT/"   # ESP Web Tools mit deutschen Texten, siehe tools/ewt-de/build.mjs
cp web/emu.js web/lessons.js "$OUT/"
bash emu/build.sh "$OUT/emu"   # Mini-CPU als WebAssembly (braucht Zig, siehe emu/build.sh)
python3 tools/make_esp_page.py --check --wasm "$OUT/emu/mini_cpu.wasm" --demo "$OUT/demo"   # Weboberfläche des Boards: Stand prüfen, Demo mit Emulation
for m in manifest.json manifest-tdisplay-s3.json; do
  sed "s/__VERSION__/$VERSION/" "web/$m" > "$OUT/$m"
done
echo "Fertig: $OUT (Version $VERSION)"
ls -lR "$OUT"
