#!/usr/bin/env bash
# Quick test of the box's API (or of the mock server): each step prints OK or FAIL.
# Usage: tools/api_smoke.sh <address> <story.mp3> [announcement.wav]
#   e.g.: tools/api_smoke.sh http://story-box.local ~/Music/wolf.mp3 announcement.wav
# The test adds an "API test" story, renames it, changes its cover, moves it, changes the
# maximum volume, then puts everything back as before and deletes the story.
set -u
BASE="${1:?missing address, e.g. http://story-box.local}"
MP3="${2:?missing MP3 file}"
WAV="${3:-}"
BASE="${BASE%/}"
FAILS=0
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

ok() { echo "OK     $1"; }
ko() { echo "FAIL   $1 ${2:-}"; FAILS=$((FAILS + 1)); }
json() { python3 -c "import json,sys; d=json.load(sys.stdin); print(eval(sys.argv[1]))" "$1"; }

INFO=$(curl -s -f "$BASE/api/info") && echo "$INFO" | json 'd["version"]' >/dev/null \
  && ok "info: version $(echo "$INFO" | json 'd["version"]'), card $(echo "$INFO" | json 'd["sdOk"]')" \
  || ko "info" "$INFO"

BEFORE=$(curl -s -f "$BASE/api/stories") && N=$(echo "$BEFORE" | json 'len(d)') \
  && ok "list: $N story(ies)" || { ko "list" "$BEFORE"; exit 1; }
ORDER_BEFORE=$(echo "$BEFORE" | json 'json.dumps([s["id"] for s in d])')

ARGS=(-F "title=API test ✓" -F "audio=@$MP3;type=audio/mpeg")
[ -n "$WAV" ] && ARGS+=(-F "announcement=@$WAV;type=audio/wav")
START=$(date +%s)
NEW=$(curl -s -f "${ARGS[@]}" "$BASE/api/stories") && ID=$(echo "$NEW" | json 'd["id"]') \
  && ok "upload: new story $ID in $(( $(date +%s) - START )) s" || { ko "upload" "$NEW"; exit 1; }

AFTER=$(curl -s -f "$BASE/api/stories")
[ "$(echo "$AFTER" | json 'd[-1]["id"]')" = "$ID" ] && [ "$(echo "$AFTER" | json 'len(d)')" = "$((N + 1))" ] \
  && ok "the new story is at the end of the list" || ko "new story at the end of the list" "$AFTER"
[ -n "$WAV" ] && { [ "$(echo "$AFTER" | json 'd[-1]["hasAnnouncement"]')" = "True" ] && ok "announcement saved" || ko "announcement saved"; }

R=$(curl -s -f -X POST -H 'Content-Type: application/json' -d '{"title":"Renamed test"}' "$BASE/api/stories/$ID/title") \
  && [ "$(curl -s "$BASE/api/stories" | json '[s["title"] for s in d if s["id"]=="'"$ID"'"][0]')" = "Renamed test" ] \
  && ok "rename" || ko "rename" "$R"

head -c 115200 /dev/urandom > "$TMP/p.rgb"
R=$(curl -s -f -F "cover=@$TMP/p.rgb;type=application/octet-stream" "$BASE/api/stories/$ID/cover") \
  && [ "$(curl -s "$BASE/api/stories" | json '[s["hasCover"] for s in d if s["id"]=="'"$ID"'"][0]')" = "True" ] \
  && curl -s -f -o "$TMP/readback.rgb" "$BASE/api/stories/$ID/cover" && cmp -s "$TMP/p.rgb" "$TMP/readback.rgb" \
  && ok "new cover" || ko "new cover" "$R"
head -c 1000 /dev/urandom > "$TMP/short.rgb"
CODE=$(curl -s -o /dev/null -w '%{http_code}' -F "cover=@$TMP/short.rgb;type=application/octet-stream" "$BASE/api/stories/$ID/cover")
rm -f "$TMP/readback.rgb"
[ "$CODE" = "400" ] && curl -s -f -o "$TMP/readback.rgb" "$BASE/api/stories/$ID/cover" && cmp -s "$TMP/p.rgb" "$TMP/readback.rgb" \
  && ok "invalid cover refused (400), old one kept" || ko "invalid cover refused" "code $CODE"

NEW_FIRST=$(curl -s "$BASE/api/stories" | json 'json.dumps(["'"$ID"'"] + [s["id"] for s in d if s["id"] != "'"$ID"'"])')
R=$(curl -s -f -X PUT -H 'Content-Type: application/json' -d "$NEW_FIRST" "$BASE/api/order") \
  && [ "$(curl -s "$BASE/api/stories" | json 'd[0]["id"]')" = "$ID" ] && ok "order: the test story moves first" || ko "order" "$R"

CODE=$(curl -s -o /dev/null -w '%{http_code}' -X PUT -H 'Content-Type: application/json' -d '["zzzzzzzz"]' "$BASE/api/order")
[ "$CODE" = "400" ] && ok "invalid order refused (400)" || ko "invalid order refused" "code $CODE"

VOL=$(curl -s -f "$BASE/api/settings" | json 'd["volumeMaxPct"]')
R=$(curl -s -f -X PUT -H 'Content-Type: application/json' -d '{"volumeMaxPct":55}' "$BASE/api/settings") \
  && [ "$(echo "$R" | json 'd["volumeMaxPct"]')" = "55" ] && ok "settings: maximum volume 55 %" || ko "settings" "$R"
CODE=$(curl -s -o /dev/null -w '%{http_code}' -X PUT -H 'Content-Type: application/json' -d '{"volumeMaxPct":"loud"}' "$BASE/api/settings")
[ "$CODE" = "400" ] && [ "$(curl -s "$BASE/api/settings" | json 'd["volumeMaxPct"]')" = "55" ] \
  && ok "invalid setting refused (400), volume unchanged" || ko "invalid setting refused" "code $CODE"
curl -s -f -X PUT -H 'Content-Type: application/json' -d "{\"volumeMaxPct\":$VOL}" "$BASE/api/settings" >/dev/null \
  && ok "settings restored to $VOL %" || ko "settings restored"

if [ -n "$WAV" ]; then
  HEAD=$(curl -s -f "$BASE/api/stories/$ID/announcement" | head -c 4)
  [ "$HEAD" = "RIFF" ] && ok "announcement playback (WAV)" || ko "announcement playback" "$HEAD"
fi

python3 - "$MP3" "$TMP/p.rgb" > "$TMP/raw" <<'PY'
import json, sys
a, p = open(sys.argv[1], 'rb').read(), open(sys.argv[2], 'rb').read()
head = json.dumps({'title': 'Raw test ✓', 'audio': len(a), 'announcement': 0, 'cover': len(p)}, ensure_ascii=False)
sys.stdout.buffer.write(head.encode() + b'\n' + a + p)
PY
START=$(date +%s)
R=$(curl -s -f -H 'Expect:' -H 'Content-Type: application/octet-stream' --data-binary "@$TMP/raw" "$BASE/api/stories/raw") \
  && ID2=$(echo "$R" | json 'd["id"]') && SIZE=$(wc -c < "$MP3") \
  && [ "$(curl -s "$BASE/api/stories" | json '[(s["title"],s["audioBytes"]) for s in d if s["id"]=="'"$ID2"'"][0]==("Raw test ✓",'"$SIZE"')')" = "True" ] \
  && curl -s -f -o "$TMP/readback2.rgb" "$BASE/api/stories/$ID2/cover" && cmp -s "$TMP/p.rgb" "$TMP/readback2.rgb" \
  && ok "raw upload in $(( $(date +%s) - START )) s" || ko "raw upload" "$R"
[ -n "${ID2:-}" ] && curl -s -f -X DELETE "$BASE/api/stories/$ID2" >/dev/null
CODE=$(head -c 5000 "$TMP/raw" | curl -s -o /dev/null -w '%{http_code}' -H 'Expect:' -H 'Content-Type: application/octet-stream' --data-binary @- "$BASE/api/stories/raw")
[ "$CODE" = "400" ] && [ "$(curl -s "$BASE/api/stories" | json 'len(d)')" = "$((N + 1))" ] \
  && ok "raw upload with wrong sizes refused (400)" || ko "raw upload with wrong sizes" "code $CODE"

R=$(curl -s -f -X DELETE "$BASE/api/stories/$ID") \
  && [ "$(curl -s "$BASE/api/stories" | json 'len(d)')" = "$N" ] && ok "delete" || ko "delete" "$R"

R=$(curl -s -f -X PUT -H 'Content-Type: application/json' -d "$ORDER_BEFORE" "$BASE/api/order") \
  && ok "original order restored" || ko "original order restored" "$R"

echo
[ "$FAILS" = 0 ] && echo "Everything is OK." || echo "$FAILS step(s) FAILED."
exit "$FAILS"
