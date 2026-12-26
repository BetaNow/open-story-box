# 3. Wire and solder

Do this with the Cardputer still closed. Its EXT port, Grove port and SD card slot are all reachable from outside, so you can test everything before you open it.

> **Always wire with the Cardputer switched off and unplugged from USB.**

![Wiring diagram](images/wiring.svg)

## Before you solder

- Put the iron on its stand each time you let go of it. Open a window. Wash your hands afterward, above all with leaded solder.
- Never solder on a lug that is already clipped into the printed body: the heat goes through the metal and melts the plastic.

## Four things never to do

- Never connect anything to **hole 2** (5V IN). It is the power input of the Cardputer.
- Never connect anything to **holes 8 and 10** (SDA, SCL). The keyboard and the sound use them.
- Never connect the knob **without its 6.8 kΩ resistor**. It would send 5 V into a chip that accepts 3.3 V.
- Never wire while the Cardputer is on or plugged in.

## Find hole 4

The EXT port has two rows of seven holes. Before you plug the screen in, find hole 4, the ground. You need the multimeter on “continuity”, the setting that beeps.

![The 14 holes of the EXT port](images/ext-port.svg)

1. Plug the Grove cable into the Cardputer. Its **black** wire is the ground. Put tape on the end of its **red** wire: it carries 5 V, and must touch nothing.
2. Put a male jumper wire in an EXT hole: its pin is easier to touch than the bottom of the hole.
3. Hold one probe on the black Grove wire, and touch the jumper wire with the other. Move from hole to hole.
4. Only one hole beeps: it is hole 4.

Hole 4 is the second of its row, counting from one end. That end is the one with holes 1 and 2. Holes 1, 3, 5, 7, 9, 11, 13 are in the other row, facing it.

**Check it.** Switch the Cardputer on and set the multimeter to 20 V DC. Keep the black probe on the black Grove wire. With the red probe, hole 6 shows about 5 V: it is the neighbor of hole 4, on the side away from hole 2. If it does not, stop: do not connect the screen, and look for hole 4 again. Switch the Cardputer off.

## The screen

Solder the row of pins that came with the screen on its back, with the pins pointing backward, so that the glass can lie flat against the shell.

Then use eight male-to-female jumper wires. Follow the names printed next to the pins, not their order.

| Pin of the screen | Goes to | Role |
|---|---|---|
| `VCC` | EXT 6 (5V OUT) | power |
| `GND` | EXT 4 | ground |
| `RES` or `RST` | EXT 1 (G3) | reset |
| `BLK` or `BL` | EXT 3 (G4) | backlight |
| `DC` or `RS` | EXT 5 (G6) | data or command |
| `SCLK`, `SCK` or `CLK` | EXT 7 (G40) | clock |
| `MOSI`, `DIN` or `SDA` | EXT 9 (G14) | data |
| `CS` | EXT 13 (G5) | select |
| `MISO`, `SDCS` | nothing | the screen’s own SD slot, not used |

Some screens call their `MOSI` pin “SDA”. It still goes to hole 9, never to hole 8.

## The buttons

Each button has two lugs, and you can swap them. One goes to the signal, the other to the ground.

| Button | Goes to | Other lug |
|---|---|---|
| Left button ◀ | EXT 14 (G15) | common ground |
| Middle button ● | Grove G1 | common ground |
| Right button ▶ | EXT 12 (G13) | common ground |

Left and right are those of the child, looking at the front of the box. From behind, they are the other way round.

For the left and right buttons, take a male-to-female jumper wire and cut off the female end. Put a 2.8 mm terminal there instead, so that you can unplug the button and mount it in the box later.

To crimp a terminal, fold the bare wire in two first, because these wires are thin. Crimp, then pull on it. If it moves, do it again.

## The volume knob

Hold the potentiometer with the shaft toward you and the three lugs down. Lug 1 is on the left.

| Lug | Goes to |
|---|---|
| Left lug (1) | the 6.8 kΩ resistor, then Grove 5V (red wire) |
| Middle lug (2) | Grove G2 |
| Right lug (3) | common ground |

Solder the resistor straight onto lug 1, then the red wire onto its other end. Slide a piece of heat-shrink tubing over the wire first: it must cover the whole resistor and both joints.

Wired this way, turning the knob clockwise makes the sound louder. If yours goes the wrong way, you do not need to solder again: there is a setting for it on the parents’ page.

## The Grove cable

Cut off the connectors at the free end. Red is 5 V and black is the ground.

**The two other wires, yellow and white, are G1 and G2, but their order can change from one brand to another.** Do not trust the colors. Connect one to the middle button and the other to the knob. The [wiring test](05-test-the-wiring.md) tells you if you have to swap them.

## The common ground

All the grounds are joined in a chain with short pieces of wire:

left button → middle button → right button → lug 3 of the knob → **black Grove wire**

At each button, put the two pieces of wire in the same terminal. Leave 3 to 5 cm of slack between the parts: they move apart when you put them in the shell. Then check with the multimeter: the black wire must beep with every ground lug.

## Clean joints

- Set the iron to about 330 to 350 °C for leaded solder.
- Put a little solder on the lug and on the wire separately, then join them.
- Slide heat-shrink tubing over every button lug.
- When everything works, and not before, put a dot of hot glue on the side of each plug so that it cannot come loose.

![Inside of the first box: the screen, the three buttons and the knob, connected to the bare Cardputer board](images/photos/inside-wired-side.jpg)

*The first box, later, during assembly: the Cardputer is already out of its case, while yours is still closed. The red plugs are the 2.8 mm terminals. The first box has some on the knob too, but solder is fine there. The wire colors are ours: yours will be different.*

Next: [Install the software](04-install-the-software.md)
