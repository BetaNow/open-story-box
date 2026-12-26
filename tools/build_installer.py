#!/usr/bin/env python3
"""Puts the web installer together: page, manifests, programs, checksums, and the parents' notice.

    pio run -d firmware -e cardputer && pio run -d tools/wiring-test
    python3 tools/build_installer.py --out dist

The page uses ESP Web Tools (https://esphome.github.io/esp-web-tools/). It expects each program as one
file starting at address 0, so the four parts PlatformIO makes are joined here.
"""
import argparse
import hashlib
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
BUILD = os.path.join(".pio", "build", "cardputer")
BOOT_APP0 = os.path.expanduser("~/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin")
# Where each part goes in the memory of an ESP32-S3, with the default_8MB.csv partitions.
BOOTLOADER, PARTITIONS, APP0, PROGRAM = 0x0, 0x8000, 0xE000, 0x10000


def read(path):
    try:
        with open(path, "rb") as f:
            return f.read()
    except FileNotFoundError:
        raise SystemExit(f"{path} is missing: run pio run first (see the top of this script)")


def version():
    ini = read(os.path.join(ROOT, "firmware", "platformio.ini")).decode("utf-8")
    return re.search(r'FW_VERSION=\\"([^\\]+)\\"', ini).group(1)


def join(build_dir, boot_app0):
    out = bytearray()
    for offset, path in ((BOOTLOADER, os.path.join(build_dir, "bootloader.bin")), (PARTITIONS, os.path.join(build_dir, "partitions.bin")),
                         (APP0, boot_app0), (PROGRAM, os.path.join(build_dir, "firmware.bin"))):
        if len(out) > offset:
            raise SystemExit(f"{path}: the part before it is too big, they overlap")
        out += b"\xff" * (offset - len(out)) + read(path)
    return bytes(out)


def main(argv=None):
    p = argparse.ArgumentParser(description="Puts the web installer together")
    p.add_argument("--out", required=True, metavar="DIR")
    p.add_argument("--firmware-dir", default=os.path.join(ROOT, "firmware", BUILD))
    p.add_argument("--wiring-dir", default=os.path.join(HERE, "wiring-test", BUILD))
    p.add_argument("--boot-app0", default=BOOT_APP0)
    args = p.parse_args(argv)

    v = version()
    programs = {
        f"open-story-box-{v}-install.bin": join(args.firmware_dir, args.boot_app0),
        f"open-story-box-{v}-update.bin": read(os.path.join(args.firmware_dir, "firmware.bin")),
        f"wiring-test-{v}.bin": join(args.wiring_dir, args.boot_app0),
    }
    files = dict(programs)
    for manifest, title, program in (("story-box", "Open Story Box", f"open-story-box-{v}-install.bin"),
                                     ("wiring-test", "Open Story Box: wiring test", f"wiring-test-{v}.bin")):
        files[manifest + ".json"] = json.dumps({
            "name": title,
            "version": v,
            "new_install_prompt_erase": True,
            "builds": [{"chipFamily": "ESP32-S3", "parts": [{"path": program, "offset": 0}]}],
        }, indent=2).encode() + b"\n"
    files["index.html"] = read(os.path.join(ROOT, "installer", "index.html")).replace(b"%VERSION%", v.encode())
    files["parents-notice.html"] = read(os.path.join(ROOT, "docs", "parents-notice.html"))
    files["SHA256SUMS.txt"] = "".join(f"{hashlib.sha256(data).hexdigest()}  {name}\n" for name, data in sorted(programs.items())).encode()

    os.makedirs(args.out, exist_ok=True)
    for name, data in files.items():
        with open(os.path.join(args.out, name), "wb") as f:
            f.write(data)
        print(f"{len(data):9d}  {name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
