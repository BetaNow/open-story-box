# 6. Open the Cardputer

Only the board and its battery go into the shell, without their plastic case.

> **This is the least documented step.** M5Stack does not publish a guide for opening the Cardputer Adv. What we know comes from the person who built the first box. The details marked **Not confirmed** still need a second pair of eyes. If you open one, please take photos and [share them](https://github.com/BetaNow/open-story-box/issues/new/choose).
>
> Opening it probably ends its warranty.

## The battery first

The Cardputer Adv has a lithium battery of 1,500 mAh. Handled gently, it is safe. Damaged, it can catch fire.

- Slide the switch to OFF, unplug the USB cable, and take the SD card out.
- Work on a clear table, without metal tools lying around.
- Do not bend, pierce, squeeze or pull the battery, and do not pull on its wires.
- If it is swollen, dented, warm, or smells sweet, **stop**. Do not charge it. Take it to a battery recycling point.

## Take the case off

1. Label the EXT wires with tape, then unplug them and the Grove cable. Take a photo too.
2. Turn the Cardputer over and remove its **four screws** with a small hex key. *Not confirmed: its size. On the older Cardputer, M5Stack gives a 2 mm key for M2 screws.*
3. Separate the two halves slowly. If something resists, look for what still holds it. Do not pry.
4. The small screen is connected by a thin flat cable. For the older model, M5Stack asks to be [very careful with this cable and its connector](https://docs.m5stack.com/en/core/Cardputer). Disconnect it: the story box does not use this screen. *Not confirmed: how this connector opens. If you see a small black or white bar, it lifts up before the cable slides out.*
5. Remove the front of the case and the keys.
6. Keep the board whole. The Stamp module, the battery under the board and the speaker stay on it. Leave them where they are, and do not unplug the battery.

**From now on the board is bare, and its battery is still connected, even when the switch is on OFF.** Put it on cardboard or cloth, never on metal, and keep screws and bits of wire away from it.

## What you should have

![The bare board, connected to the parts in the shell](images/photos/inside-wired.jpg)

*On the right: the bare board of the first box. You can see the rows of small key switches, the Stamp module in the corner, the SD card slot, and the white Grove plug.*

Two threaded brass studs stick out of the top of the board, 41.5 mm apart. The two M2 screws will go down through them, into the shell.

## Check that it still works

Put the SD card back in, plug the EXT wires and the Grove cable in again, and slide the switch to ON. The 2″ screen must light up. Then switch off again.

Now check the test pieces `test_e3` and `test_e9`: see [Print the shell](02-print-the-shell.md). If they fit, print the body and the bottom.

Next: [Assemble](07-assemble.md)
