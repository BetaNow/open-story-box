# Open Story Box

![The first Open Story Box: a green box with a rugby pitch, three big buttons, a small screen and a rugby ball as a volume knob](docs/images/photos/box.jpg)

**A story player for young children that you build yourself.** Three big buttons, a volume knob, a small screen for the cover, and your own MP3 files. No subscription, no account, no ads. Parents add stories from their phone or computer, over the home WiFi.

- The child picks a story with ◀ and ▶, and the box says its title out loud. ● plays and pauses, and the box remembers the place.
- The volume has a limit that parents set.
- The WiFi is off until a parent opens it.
- Everything stays at home: the stories are on a memory card inside the box.

> **Before you build one.** This is a hobby project, not a certified toy. It contains small parts and a lithium battery. An adult builds it, glues the small parts, and stays near the child who uses it. It is not for children under 3, nor for a child who still puts things in their mouth. Do not leave a young child alone with a headphone or charging cable. Choose children’s headphones, limited to 85 dB or less.

## Where the project stands

One box exists. It was given to a child, and it works. This repository is a clean, English version of it, and **nobody has built a box from these files yet**.

| Part | State |
|---|---|
| Electronics and wiring | Built and used on the first box |
| Rugby shell | Printed and mounted on the first box. The published files change two details: the ON/OFF labels and the typeface of the name |
| Classic, Football and Space shells | Drawn and checked by automatic tests, **never printed** |
| Software in French | Runs on the first box |
| Software in English (this one), with its four models | Automatic tests only, **never run on a real box** |
| Android phones, a whole evening on battery, two days asleep, how long a charge takes | **Not checked** |
| Charging only with the switch on ON | Written by M5Stack, not measured |

Would you like to build the first one from here? Please do, and [tell us how it went](https://github.com/BetaNow/open-story-box/issues/new/choose). The word “beta” goes away when someone has.

## Four models

![Classic, Rugby, Football and Space](docs/images/3d/models.jpg)

*3D pictures.* The box, the wiring and the assembly are the same for all of them. Classic prints in single colors. The others need a printer that changes filament by itself. You can add a name, or [make your own model](docs/11-make-your-own-model.md).

## Build it

You need about €95 of parts, a 3D printer (yours, a friend’s, or a printing service), a soldering iron, and a weekend. You do not need to know how to program.

1. [Shopping list](docs/01-shopping-list.md)
2. [Print the shell](docs/02-print-the-shell.md)
3. [Wire and solder](docs/03-wiring.md)
4. [Install the software](docs/04-install-the-software.md), from your browser
5. [Test the wiring](docs/05-test-the-wiring.md)
6. [Open the Cardputer](docs/06-open-the-cardputer.md)
7. [Assemble](docs/07-assemble.md)
8. [First start and WiFi](docs/08-first-start.md)
9. [Add stories](docs/09-add-stories.md)

Stuck? See [Troubleshooting](docs/10-troubleshooting.md). For the family, print the [parents’ notice](https://betanow.github.io/open-story-box/parents-notice.html).

## What is inside

![Exploded view](docs/images/3d/exploded.jpg)

An [M5Stack Cardputer Adv](https://docs.m5stack.com/en/core/Cardputer-Adv) without its case: a small computer with WiFi, sound, a battery and a card slot. Around it, a 2″ screen, three arcade buttons and a volume knob.

The parents’ page is served by the box itself:

![The parents’ page](docs/images/page/computer.png)

## Change it

The code is in English, tested, and has few dependencies. [Build from source](docs/12-build-from-source.md) explains the folders, the tests, and how to work without a box. [Contributions](CONTRIBUTING.md) are welcome.

## Licenses

| What | License | In short |
|---|---|---|
| Software | [GNU GPL v3](LICENSE) | Open source. Use it, change it, share it under the same license. |
| Shell, guides, pictures | [CC BY-NC-SA 4.0](LICENSES/README.md) | Use them, change them and share them, with credit and under the same license. **Do not sell them.** |

Paying a service to print your own box is fine. Selling boxes or printed parts made from these designs is not.

Libraries, typeface and voice: see [Credits](CREDITS.md). This project is not affiliated with M5Stack or DFRobot.
