#!/bin/bash
# Sheet of all the box's screens, without the box:  bash tools/screen-preview/preview.sh output.png [model]
# model: classic (default), rugby, football or space
# (build the firmware once first: the QR code comes from the M5GFX library)
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
core="$here/../../firmware/lib/storybox_core/src"
qr="$here/../../firmware/.pio/libdeps/cardputer/M5GFX/src/lgfx/utility"
output="${1:?usage: preview.sh output.png [model]}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
clang -O2 -w -I "$qr" -c "$qr/lgfx_qrcode.c" -o "$tmp/qr.o"
clang++ -std=gnu++17 -O2 -Wall -Wextra -I "$core" -I "$qr" "$here/preview.cpp" \
  "$core"/{band,font,font_data,marquee,model,scenes,text,theme}.cpp "$tmp/qr.o" -o "$tmp/preview"
"$tmp/preview" "$tmp/preview.ppm" "${2:-classic}"
sips -s format png "$tmp/preview.ppm" --out "$output" >/dev/null
echo "$output"
