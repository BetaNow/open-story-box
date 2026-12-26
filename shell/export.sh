#!/usr/bin/env bash
# Exports every STL of the shell to shell/stl/ and checks them.
# Usage:  bash shell/export.sh
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
OPENSCAD="$HERE/tools/openscad.sh"
STL="$HERE/tools/stl.py"
mkdir -p "$HERE/stl"
LOG="$HERE/stl/.log.txt"
trap 'rm -f "$LOG"' EXIT

# Tests first: a setting that makes two parts touch stops everything.
echo "Checking the model (tests)…"
if ! bash "$HERE/tests/run.sh" >"$LOG" 2>&1; then
  echo "FAILED: the tests do not pass, nothing is exported:" >&2
  grep -A15 "^FAILED" "$LOG" >&2
  exit 1
fi

parts="body body_inlay handle bottom knob_main knob_accent plugs test_e1 test_e2 test_e3_body test_e3_bottom test_e5 test_e7 test_e9"
if grep -q -E '^grass_stripes *= *true' "$HERE/settings.scad"; then parts="$parts body_grass"; fi

# export_part PART FILE [OpenSCAD options...]
export_part() {
  local part="$1" out="$2"
  shift 2
  if ! "$OPENSCAD" -D "part=\"$part\"" "$@" -o "$out" "$HERE/shell.scad" >"$LOG" 2>&1; then
    echo "FAILED: OpenSCAD could not export $part. Details:" >&2
    tail -15 "$LOG" >&2
    exit 1
  fi
  if grep -q -E "WARNING|ERROR" "$LOG"; then
    echo "FAILED: OpenSCAD reports a problem with $part:" >&2
    grep -E "WARNING|ERROR" "$LOG" >&2
    exit 1
  fi
}

for p in $parts; do
  echo "Exporting $p…"
  out="$HERE/stl/$p.stl"
  export_part "$p" "$out"
  if [ "$p" = "body_inlay" ] || [ "$p" = "body_grass" ]; then
    python3 -I "$STL" check "$out" --max 256 --on-bed --inside "$HERE/stl/body.stl"
  elif [ "$p" = "knob_accent" ]; then   # carried by knob_main, and the lace sticks out: no --on-bed, no --inside
    python3 -I "$STL" check "$out" --max 256
  else
    python3 -I "$STL" check "$out" --max 256 --on-bed
  fi
done

# The body with the child's real name: read from shell/child_name.txt and written to
# shell/stl/personal/, both ignored by git, so the name never enters the project history.
if [ -f "$HERE/child_name.txt" ]; then
  name="$(head -n 1 "$HERE/child_name.txt" | tr -d '"\\\r')"
  if [ -n "$name" ]; then
    mkdir -p "$HERE/stl/personal"
    for p in body body_inlay; do
      echo "Exporting $p with the name…"
      export_part "$p" "$HERE/stl/personal/$p.stl" -D "child_name=\"$name\""
    done
    python3 -I "$STL" check "$HERE/stl/personal/body.stl" --max 256 --on-bed
    python3 -I "$STL" check "$HERE/stl/personal/body_inlay.stl" --max 256 --on-bed --inside "$HERE/stl/personal/body.stl"
    echo "The body with the name is in shell/stl/personal/."
  fi
fi
echo "Done: the STL files are in shell/stl/."
