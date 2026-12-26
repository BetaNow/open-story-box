#!/usr/bin/env bash
# Runs the shell tests.
#   bash shell/tests/run.sh           all tests
#   bash shell/tests/run.sh pattern   only the files whose name contains "pattern"
# Kinds of tests:
#   test_*.py     Python tests (unittest)
#   test_*.scad   OpenSCAD assertions: passes with no ERROR and no WARNING
#   solid_*.scad  the part must exist and be a closed solid
#   empty_*.scad  the intersection must be empty (no collision)
# A file whose kind is followed by "model" (solid_model_body.scad…) runs once for each box model.
set -uo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
SHELL_DIR="$(dirname "$HERE")"
OPENSCAD="$SHELL_DIR/tools/openscad.sh"
STL="$SHELL_DIR/tools/stl.py"
PATTERN="${1:-}"
MODELS="classic rugby football space"
# OpenSCAD's message when the rendered object is empty (see the calibration tests).
EMPTY_MESSAGE="Current top level object is empty"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

render() { "$OPENSCAD" ${model:+-D "model=\"$model\""} -o "$1" "$2"; }

# Results go to one file per test, shown in order at the end: the tests run several at a time.
JOBS="$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)"
result() { if [ "$1" = 0 ]; then echo "OK      $2"; else echo "FAILED  $2"; [ -n "${3:-}" ] && sed 's/^/        /' "$3" | tail -15; fi >"$TMP/$number.result"; }

# run_one FILE MODEL (empty: not a per-model test)
run_one() {
  local f="$1" model="$2" file name log code
  file="$(basename "$f")"
  name="$file${model:+ ($model)}"
  log="$TMP/$name.log"
  case "$file" in
    test_*.py)
      python3 -I -m unittest discover -s "$HERE" -p "$name" >"$log" 2>&1
      result $? "$name" "$log" ;;
    test_*.scad)
      render "$TMP/$name.echo" "$f" >"$log" 2>&1
      code=$?
      # failed assertions are written to the .echo file, not to the output
      [ -f "$TMP/$name.echo" ] && cat "$TMP/$name.echo" >>"$log"
      if [ $code = 0 ] && ! grep -q -E "ERROR|WARNING" "$log"; then result 0 "$name"; else result 1 "$name" "$log"; fi ;;
    solid_*.scad)
      render "$TMP/$name.stl" "$f" >"$log" 2>&1
      code=$?
      if [ $code = 0 ] && ! grep -q -E "ERROR|WARNING" "$log" && python3 -I "$STL" check "$TMP/$name.stl" >>"$log" 2>&1; then
        result 0 "$name"; else result 1 "$name" "$log"; fi ;;
    empty_*.scad)
      render "$TMP/$name.stl" "$f" >"$log" 2>&1
      if grep -q "$EMPTY_MESSAGE" "$log" && ! grep -v "$EMPTY_MESSAGE" "$log" | grep -q -E "ERROR|WARNING"; then
        result 0 "$name"; else result 1 "$name" "$log"; fi ;;
  esac
}

n=1000
for f in "$HERE"/test_*.py "$HERE"/test_*.scad "$HERE"/solid_*.scad "$HERE"/empty_*.scad; do
  [ -e "$f" ] || continue
  file="$(basename "$f")"
  case "$file" in *"$PATTERN"*) ;; *) continue ;; esac
  case "$file" in test_model_*|solid_model_*|empty_model_*) models="$MODELS" ;; *) models="-" ;; esac
  for model in $models; do
    while [ "$(jobs -rp | wc -l)" -ge "$JOBS" ]; do sleep 0.05; done
    n=$((n + 1))
    number=$n run_one "$f" "${model#-}" &
  done
done
wait

cat "$TMP"/*.result 2>/dev/null
ok="$(cat "$TMP"/*.result 2>/dev/null | grep -c "^OK ")"
failed="$(cat "$TMP"/*.result 2>/dev/null | grep -c "^FAILED ")"
# a test that left no result at all counts as failed
failed=$((failed + n - 1000 - ok - failed))
if [ "$n" = 1000 ]; then echo "FAILED: no test matches \"$PATTERN\""; exit 1; fi
echo "Total: $ok OK, $failed FAILED"
[ "$failed" = 0 ]
