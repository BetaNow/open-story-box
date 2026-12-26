#!/usr/bin/env bash
# Runs the shell tests.
#   bash shell/tests/run.sh           all tests
#   bash shell/tests/run.sh pattern   only the files whose name contains "pattern"
# Kinds of tests:
#   test_*.py     Python tests (unittest)
#   test_*.scad   OpenSCAD assertions: passes with no ERROR and no WARNING
#   solid_*.scad  the part must exist and be a closed solid
#   empty_*.scad  the intersection must be empty (no collision)
set -uo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
SHELL_DIR="$(dirname "$HERE")"
OPENSCAD="$SHELL_DIR/tools/openscad.sh"
STL="$SHELL_DIR/tools/stl.py"
PATTERN="${1:-}"
# OpenSCAD's message when the rendered object is empty (see the calibration tests).
EMPTY_MESSAGE="Current top level object is empty"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

ok=0; failed=0
result() { if [ "$1" = 0 ]; then echo "OK      $2"; ok=$((ok + 1)); else echo "FAILED  $2"; [ -n "${3:-}" ] && sed 's/^/        /' "$3" | tail -15; failed=$((failed + 1)); fi; }

for f in "$HERE"/test_*.py "$HERE"/test_*.scad "$HERE"/solid_*.scad "$HERE"/empty_*.scad; do
  [ -e "$f" ] || continue
  name="$(basename "$f")"
  case "$name" in *"$PATTERN"*) ;; *) continue ;; esac
  log="$TMP/$name.log"
  case "$name" in
    test_*.py)
      python3 -I -m unittest discover -s "$HERE" -p "$name" >"$log" 2>&1
      result $? "$name" "$log" ;;
    test_*.scad)
      "$OPENSCAD" -o "$TMP/$name.echo" "$f" >"$log" 2>&1
      code=$?
      # failed assertions are written to the .echo file, not to the output
      [ -f "$TMP/$name.echo" ] && cat "$TMP/$name.echo" >>"$log"
      if [ $code = 0 ] && ! grep -q -E "ERROR|WARNING" "$log"; then result 0 "$name"; else result 1 "$name" "$log"; fi ;;
    solid_*.scad)
      "$OPENSCAD" -o "$TMP/$name.stl" "$f" >"$log" 2>&1
      code=$?
      if [ $code = 0 ] && ! grep -q -E "ERROR|WARNING" "$log" && python3 -I "$STL" check "$TMP/$name.stl" >>"$log" 2>&1; then
        result 0 "$name"; else result 1 "$name" "$log"; fi ;;
    empty_*.scad)
      "$OPENSCAD" -o "$TMP/$name.stl" "$f" >"$log" 2>&1
      if grep -q "$EMPTY_MESSAGE" "$log" && ! grep -v "$EMPTY_MESSAGE" "$log" | grep -q -E "ERROR|WARNING"; then
        result 0 "$name"; else result 1 "$name" "$log"; fi ;;
  esac
done

echo "Total: $ok OK, $failed FAILED"
[ "$failed" = 0 ]
