#!/usr/bin/env bash
# Makes the files to print.
#
#   bash shell/export.sh          your own box, from shell/settings.scad (model, name, clearances):
#                                 everything goes to shell/my-box/, which git ignores
#   bash shell/export.sh --all    the files of the repository: the four models, without a name,
#                                 in shell/stl/ and shell/3mf/
#
# The tests run first: a setting that makes two parts touch stops everything.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
OPENSCAD="$HERE/tools/openscad.sh"
STL="$HERE/tools/stl.py"
MAKE_3MF="$HERE/tools/make_3mf.py"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
TESTS="test_e1 test_e2 test_e3_body test_e3_bottom test_e5 test_e7 test_e9"

fail() { echo "FAILED: $1" >&2; exit 1; }

echo "Checking the shell (tests)…"
if ! bash "$HERE/tests/run.sh" >"$TMP/tests.log" 2>&1; then
  grep -A15 "^FAILED" "$TMP/tests.log" >&2
  fail "the tests do not pass, nothing is exported"
fi

# export_part PART FILE [OpenSCAD options…]: an empty part (no decoration) leaves no file.
export_part() {
  local part="$1" out="$2" log="$TMP/$1.$$.$RANDOM.log" check=(--max 256 --on-bed)
  shift 2
  if ! "$OPENSCAD" --export-format binstl -D "part=\"$part\"" "$@" -o "$out" "$HERE/shell.scad" >"$log" 2>&1; then
    if grep -q "Current top level object is empty" "$log" && [[ "$part" == body_* ]]; then rm -f "$out"; return 0; fi
    tail -15 "$log" >&2
    fail "OpenSCAD could not export $part"
  fi
  if grep -E "WARNING|ERROR" "$log" >&2; then fail "OpenSCAD reports a problem with $part"; fi
  # held by the other color, off the build plate
  if [ "$part" = knob_accent ]; then check=(--max 256); fi
  python3 -I "$STL" check "$out" "${check[@]}" || fail "$part"
}

# export_parts FOLDER "PART PART…" [OpenSCAD options…]: all at the same time.
export_parts() {
  local folder="$1" parts="$2" pids=() p
  shift 2
  mkdir -p "$folder"
  for p in $parts; do export_part "$p" "$folder/$p.stl" "$@" & pids+=($!); done
  for p in "${pids[@]}"; do wait "$p" || exit 1; done
}

# Suggested filament colors: body, decoration, knob, its second color.
colors() {
  case "$1" in
    classic) echo "#C9CDD2 #FFFFFF #44484F #FFFFFF" ;;
    rugby) echo "#12804A #FFFFFF #F08A24 #1A1A1A" ;;
    football) echo "#4FB03A #FFFFFF #FFFFFF #1A1A1A" ;;
    space) echo "#1C2A63 #FFFFFF #F58A2C #F5C542" ;;
  esac
}

# make_3mf MODEL FOLDER_OF_STL PREFIX: the two parts that can have two colors.
make_3mf() {
  local body inlay main accent parts
  read -r body inlay main accent <<<"$(colors "$1")"
  parts="Body=$2/body.stl:$body"
  if [ -f "$2/body_inlay.stl" ]; then parts="$parts+$2/body_inlay.stl:$inlay"; fi
  if [ -f "$2/body_grass.stl" ]; then parts="$parts+$2/body_grass.stl:#5DBB63"; fi
  python3 -I "$MAKE_3MF" -o "$3body.3mf" "$parts"
  python3 -I "$MAKE_3MF" -o "$3knob.3mf" "Volume knob=$2/knob_main.stl:$main+$2/knob_accent.stl:$accent"
}

make_test_3mf() {   # FOLDER_OF_STL OUTPUT
  local args=() p
  for p in $TESTS; do args+=("$p=$1/$p.stl:#C9CDD2"); done
  python3 -I "$MAKE_3MF" -o "$2" "${args[@]}"
}

if [ "${1:-}" = "--all" ]; then
  mkdir -p "$HERE/3mf"
  export_parts "$HERE/stl/common" "bottom plugs $TESTS" -D 'child_name=""'
  make_test_3mf "$HERE/stl/common" "$HERE/3mf/test_pieces.3mf"
  for m in classic rugby football space; do
    echo "Model: $m"
    export_parts "$HERE/stl/$m" "body body_inlay handle knob_main knob_accent" -D "model=\"$m\"" -D 'child_name=""' -D 'grass_stripes=false'
    make_3mf "$m" "$HERE/stl/$m" "$HERE/3mf/${m}_"
  done
  echo "Done: shell/stl/ and shell/3mf/."
  exit 0
fi
[ -z "${1:-}" ] || fail "unknown option: $1"

model="$(sed -n 's/^model *= *"\([a-z]*\)".*/\1/p' "$HERE/settings.scad")"
name_option=()
if [ -f "$HERE/child_name.txt" ]; then
  name="$(head -n 1 "$HERE/child_name.txt" | tr -d '"\\\r')"
  name_option=(-D "child_name=\"$name\"")
fi
out="$HERE/my-box"
echo "Your box: $model"
export_parts "$out" "body body_inlay body_grass handle knob_main knob_accent bottom plugs $TESTS" ${name_option[@]+"${name_option[@]}"}
make_3mf "$model" "$out" "$out/"
make_test_3mf "$out" "$out/test_pieces.3mf"
echo "Done: everything is in shell/my-box/."
