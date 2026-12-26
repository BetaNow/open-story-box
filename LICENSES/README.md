# Licenses

This repository has two licenses, because it holds two kinds of things.

## The software: GNU GPL v3

Everything in `firmware/`, `web/`, `installer/`, `tools/` and `.github/`, and the scripts in `shell/` (`*.sh`, `*.py`): [GNU General Public License, version 3](../LICENSE), or any later version.

Copyright © 2026 BetaNow and contributors.

The program that runs on the box includes ESP8266Audio, which is under the GPL. This is why the whole program is.

**Exception:** `firmware/lib/WebServer/` is a modified copy of the web server of the ESP32 Arduino core. It stays under the [GNU LGPL, version 2.1](LGPL-2.1.txt) or later. The two files we changed, `Parsing.cpp` and `WebServer.h`, say so at the top.

## The shell, the guides and the pictures: CC BY-NC-SA 4.0

The OpenSCAD designs, STL and 3MF files in `shell/`, everything in `docs/`, and the pictures: [Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International](https://creativecommons.org/licenses/by-nc-sa/4.0/). The [full text](https://creativecommons.org/licenses/by-nc-sa/4.0/legalcode.en) is on the Creative Commons website.

Copyright © 2026 BetaNow and contributors.

You may use, change and share them if you:

- give credit, for example: “Open Story Box by BetaNow, CC BY-NC-SA 4.0”, with a link to this repository;
- say what you changed;
- share your version under the same license;
- do not use them commercially.

What this means here:

- Printing a box for yourself, your family, a friend or a class: yes.
- Paying a printing service to print *your* box: yes.
- Selling boxes, kits or printed parts made from these designs: no.

These designs are not “open source” in the usual sense of the word, because of the last rule. The software is.

## What belongs to others

The libraries, the typeface and the voice keep their own licenses. They are listed in [Credits](../CREDITS.md), and the texts are in [`third-party/`](third-party).
