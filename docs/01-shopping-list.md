# 1. Shopping list

You need about €95 of parts, plus plastic to print the shell, plus tools if you do not have them.

> **Safety.** This is a hobby project, not a certified toy. It has small parts and a lithium battery. An adult builds it, glues the small parts, and stays near the child who uses it. It is not for children under 3, nor for a child who still puts things in their mouth.

Prices were read on the shops’ websites on December 26, 2026, tax included. They change: check before you order.

## Electronics

These are the parts of the first box. It works with them.

| Qty | Part | What matters if you buy another one | Price seen |
|---|---|---|---|
| 1 | **M5Stack Cardputer Adv** (K132-ADV) | No substitute. The older Cardputer has another board and does not fit. | €37.60 at [GoTronic](https://www.gotronic.fr/art-module-cardputer-stamp3--49750.htm) (code 39634, **out of stock** that day) |
| 1 | **2″ screen, DFRobot DFR0664** | No substitute: the shell is made for its size (35.7 × 60 mm) and the software for its chip (ST7789, 240 × 320). | €19.50 at [GoTronic](https://www.gotronic.fr/art-module-afficheur-ips-2-dfr0664-32642.htm) (code 37040), $17.90 at [DFRobot](https://www.dfrobot.com/product-2071.html) |
| 3 | **Arcade buttons, 23.5 mm, snap-in** (BD23) | Hole of 23.5 mm, rim of 27 mm at most, no deeper than 36 mm with its wires, 2.8 mm lugs. | €2.50 each at [GoTronic](https://www.gotronic.fr/art-bouton-poussoir-arcade-noir-bd23n-29597.htm) (black: code 07570) |
| 1 | **10 kΩ linear potentiometer, Piher PC16** | 16 mm body, M10 thread, 6 mm plastic shaft, linear (not logarithmic, not “audio”). | €2.10 at [GoTronic](https://www.gotronic.fr/art-potentiometre-lineaire-piher-10k-937-2987.htm) (code 04506) |
| 1 | **6.8 kΩ resistor**, 1/4 W | Do not skip it: it protects the Cardputer from 5 V. | a few cents |
| 1 | **Grove cable with 4 female wires**, 30 cm | Any Grove (HY2.0-4P) cable will do: you cut the other end. | €4.20 for 5 at [GoTronic](https://www.gotronic.fr/art-5-cables-30-cm-grove-4-contacts-femelles-19069.htm) (code 31424) |
| 10 | **Jumper wires, male to female**, 13 to 20 cm | Male ends go into the Cardputer’s EXT port, female ends onto the screen. | €1.50 for 10 at [GoTronic](https://www.gotronic.fr/art-pack-de-10-cables-de-connexion-m-f-bbj21-27098.htm) (code 12335) |
| 1 | **microSD card, 32 GB or less** | Larger cards are not in FAT32, the only format the box reads. | €19.99 at [GoTronic](https://www.gotronic.fr/cat-cartes-microsd-classe-10-2425.htm), often less elsewhere |

**Other shops for the Cardputer Adv**, found by a web search, never ordered from: [DigiKey](https://www.digikey.com/en/products/detail/m5stack-technology-co-ltd/K132-ADV/27685158), [RobotShop](https://www.robotshop.com/products/m5stack-cardputer-adv-esp32-s3), [The Pi Hut](https://thepihut.com/products/m5stack-cardputer-adv).

**Outside France**, look for “24 mm snap-in arcade button” and measure before you buy. *Equivalent, not tried.* Print test piece E1 first, and change `button_clearance` if needed.

### Which colors of buttons?

| Model | ◀ and ▶ | ● |
|---|---|---|
| Classic | white | black |
| Rugby | yellow | white |
| Football (soccer) | white | red |
| Space | yellow | white |

Any colors work. The first box has yellow and white BD23 buttons, but we could not find a product page for each color again.

## Hardware for the shell

| Qty | Part | Used for |
|---|---|---|
| 4 | M3 brass inserts to melt into plastic, 4 mm long, 5 mm wide | closing the box |
| 4 | M3 socket head screws, 10 or 12 mm (8 to 16 mm fit) | closing the box |
| 2 | M3 socket head screws, 12 mm (16 mm fit) | holding the handle |
| 2 | M2 screws, 10 mm | holding the Cardputer board |
| 1 | 2 mm double-sided foam tape, about 70 × 25 mm | under the battery |
| 4 | round felt or rubber pads, 10 mm wide, 2 mm thick | feet |
| 6 | insulated female terminals, 2.8 mm | plugging the wires onto the buttons, see below |
| | thin stranded wire, about 50 cm (0.2 to 0.3 mm², AWG 24 to 22) | the common ground |
| | heat-shrink tubing, 3 to 6 mm | button lugs, resistor |
| | threadlocker, epoxy glue, super glue, hot glue | see [Assemble](07-assemble.md) |

## Plastic

PLA, about 250 g in all with the test pieces. This is an estimate: your slicer gives the exact figure. See [Print the shell](02-print-the-shell.md) for the colors of each model.

- **Classic** prints in single colors: any printer will do. Only its knob has a small white mark, which you can print in the same color as the rest.
- **Rugby, Football and Space** have a drawing in a second color set into the face. You need a printer that changes filament by itself.

## Tools

- A soldering iron with adjustable temperature and a stand, and solder. The iron also melts the inserts in.
- A multimeter with a continuity beep.
- A wire stripper, flush cutters, and the crimping tool made for your 2.8 mm insulated terminals.
- A small saw for the shaft of the knob, a craft knife, and safety glasses.
- A lighter or a heat gun for the heat-shrink tubing.
- Small hex keys: 2.5 mm for the M3 screws, and a smaller one for the case of the Cardputer.
- Small screwdrivers, and tape to label the wires.
- A computer, a USB-C cable that carries data, and a microSD card reader.

**Why terminals?** The buttons go into the box from outside and their wires from inside. Once wires are soldered from one button to the next, they no longer fit. With terminals, as on the first box, you unplug, mount, and plug again. Without them, you have to solder a second time, inside the box.

## Headphones

You need a pair to test the box before you close it. For the child, choose children’s headphones, limited to 85 dB or less. For long listening, the World Health Organization advises less than that for children: [75 dB for 40 hours a week](https://www.who.int/publications/i/item/9789241515276).

Next: [Print the shell](02-print-the-shell.md)
