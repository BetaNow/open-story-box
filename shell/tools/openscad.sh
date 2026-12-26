#!/usr/bin/env bash
# Runs OpenSCAD with the fast "manifold" backend when it exists.
# Usage: tools/openscad.sh [OpenSCAD arguments...]
set -euo pipefail

if command -v openscad >/dev/null 2>&1; then
  bin=$(command -v openscad)
else
  bin=""
  for app in /Applications/OpenSCAD*.app; do
    if [ -x "$app/Contents/MacOS/OpenSCAD" ]; then bin="$app/Contents/MacOS/OpenSCAD"; break; fi
  done
fi
if [ -z "$bin" ]; then
  echo "OpenSCAD not found. Install it with: brew install --cask openscad@snapshot" >&2
  exit 127
fi

usage=$("$bin" --help 2>&1 || true)
if grep -q -- "--backend" <<<"$usage"; then
  exec "$bin" --backend=manifold "$@"
elif grep -q "manifold" <<<"$usage"; then
  exec "$bin" --enable=manifold "$@"
else
  exec "$bin" "$@"
fi
