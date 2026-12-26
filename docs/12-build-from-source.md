# 12. Build from source

For people who want to change the software or the shell. To build a box, you do not need this page.

## What is where

| Folder | What |
|---|---|
| `firmware/` | the program of the box: C++, Arduino, PlatformIO |
| `firmware/lib/storybox_core/` | everything that can be tested without a box: state machine, screens, settings, volume |
| `web/` | the parents’ page: plain JavaScript, no framework, packed into the firmware |
| `shell/` | the printed shell, in OpenSCAD |
| `installer/` | the installation page |
| `tools/` | mock server, screen preview, wiring test, build scripts |

## What you need

- Python 3 and [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html)
- Node.js 22 or later, for the page’s tests and the mock server
- The development version of [OpenSCAD](https://openscad.org/downloads.html#snapshots), for the shell

There is nothing else to install: the page has no dependencies, and PlatformIO downloads its libraries.

## Run the tests

From the project folder:

```bash
node --test "web/test/*.test.mjs"
```

```bash
python3 -m unittest discover -s tools -p "test_*.py"
```

```bash
pio test -d firmware -e native
```

```bash
bash shell/tests/run.sh
```

## Build and send

```bash
pio run -d firmware -e cardputer -t upload
```

The page is packed into the firmware by `tools/build_web.py`, by itself, at each build.

## Work without a box

The parents’ page, on your computer, at <http://localhost:8080>:

```bash
node tools/mock-server.mjs
```

It has the same API as the box, and options for the awkward cases: `--no-sd`, `--full`, `--many`, `--empty`.

All the screens of the box, drawn by the same code:

```bash
bash tools/screen-preview/preview.sh preview.png rugby
```

Build the firmware once first: the preview uses one of its libraries. It needs a Mac, because it converts the picture with `sips`.

A ready SD card, from a folder of MP3 files, without WiFi:

```bash
python3 tools/seed_sd.py --help
```

## Test on a real box

With the box on your WiFi and its page open:

```bash
bash tools/api_smoke.sh http://story-box.local story.mp3
```

`story.mp3` is any MP3 file. The test adds a story, changes it, deletes it, and puts the settings back.

## The pins

[`firmware/src/pins.h`](../firmware/src/pins.h) is the only reference. The wiring test includes this file, and `tools/build_wiring_diagram.py` draws the diagram of the guide from it. A test fails if the guide says something else.

## Things that took time to find

- The board must be forced to `board_M5CardputerADV`: automatic detection takes it for a bare Stamp-S3.
- The screen starts at 4 MHz, then runs at 10 MHz. Faster is not reliable with jumper wires.
- The screen and the SD card share the same bus. Never read one while you write to the other.
- The WebServer library is a copy of the Arduino one, with one change: an upload that sends nothing for 15 seconds is stopped. Without it, a phone that locks in the middle of an upload blocks the box.
- The page is plain HTTP on a home network. The browser therefore refuses some features there: no cache for the voice, no WebGPU.

## Make a release

1. Change `FW_VERSION` in `firmware/platformio.ini`, and write `CHANGELOG.md`.
2. If the shell changed: `bash shell/export.sh --all`.
3. Check that nothing private is about to be published. The list of words stays on your computer:

```bash
python3 tools/check_release.py --private-words ~/private-words.txt
```

4. Push a tag such as `v1.0.0-beta.2`. GitHub runs the tests, builds the programs and the checksums, and makes a **draft** release.
5. Read the draft on GitHub, then publish it.
6. In the Actions tab, run **Installation page** from the main branch, with the tag. The page is then online.

Only once, for a new repository: in Settings → Pages, choose **GitHub Actions** as the source. The repository must be public.
