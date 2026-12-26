#!/usr/bin/env python3
"""Fills a story box microSD card from a folder of MP3 files.

Usage: python3 tools/seed_sd.py <mp3_folder> <card_root> [--cover-test]

For each MP3 in the folder (in file name order), creates /stories/<id>/audio.mp3 and
/stories/<id>/info.json ({"title": ...}), then appends the new stories to /order.json.
A story whose title is already on the card is skipped. With --cover-test, the first story added
gets a test cover (cover.rgb: 240 × 240 big-endian RGB565 pixels, a gradient).
Spoken announcements are not made here: the parents' page does that.
"""
import argparse
import json
import os
import re
import secrets
import shutil
import sys
import unicodedata

COVER_SIZE = 240


def title_from_filename(name: str) -> str:
    """Same rules as titleFromFilename() of the page (web/lib/names.js)."""
    name = unicodedata.normalize("NFC", name)
    base = re.sub(r"\.[^.]*$", "", name.strip())
    base = re.sub(r"^\s*\d{1,3}\s*[-._]\s*", "", base)
    base = base.replace("_", " ")
    return re.sub(r"\s+", " ", base).strip()


def gradient_rgb565() -> bytes:
    out = bytearray()
    for y in range(COVER_SIZE):
        for x in range(COVER_SIZE):
            r = x * 31 // (COVER_SIZE - 1)
            g = y * 63 // (COVER_SIZE - 1)
            b = 31 - r
            v = (r << 11) | (g << 5) | b
            out += bytes(((v >> 8) & 0xFF, v & 0xFF))
    return bytes(out)


def read_json(path, default):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError):
        return default


def write_json(path, data):
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(data, f, ensure_ascii=False)
    os.replace(tmp, path)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("mp3_folder")
    ap.add_argument("card_root")
    ap.add_argument("--cover-test", action="store_true")
    a = ap.parse_args()

    stories_dir = os.path.join(a.card_root, "stories")
    os.makedirs(stories_dir, exist_ok=True)

    existing = {}
    for sid in sorted(os.listdir(stories_dir)):
        if sid.startswith(".") or not os.path.isfile(os.path.join(stories_dir, sid, "audio.mp3")):
            continue
        existing[sid] = read_json(os.path.join(stories_dir, sid, "info.json"), {}).get("title", sid)
    order = [i for i in read_json(os.path.join(a.card_root, "order.json"), []) if i in existing]
    order += [i for i in sorted(existing) if i not in order]
    known_titles = set(existing.values())

    mp3s = sorted(f for f in os.listdir(a.mp3_folder)
                  if f.lower().endswith(".mp3") and not f.startswith("."))
    added = []
    for f in mp3s:
        title = title_from_filename(f)
        if title in known_titles:
            print(f"already on the card, skipped: {title}")
            continue
        sid = secrets.token_hex(4)
        while sid in existing or sid in added:
            sid = secrets.token_hex(4)
        d = os.path.join(stories_dir, sid)
        os.makedirs(d)
        shutil.copyfile(os.path.join(a.mp3_folder, f), os.path.join(d, "audio.mp3"))
        write_json(os.path.join(d, "info.json"), {"title": title})
        if a.cover_test and not added:
            with open(os.path.join(d, "cover.rgb"), "wb") as out:
                out.write(gradient_rgb565())
        added.append(sid)
        known_titles.add(title)
        print(f"added: {title} ({sid})")

    write_json(os.path.join(a.card_root, "order.json"), order + added)
    print(f"{len(added)} story(ies) added, {len(order) + len(added)} on the card.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
