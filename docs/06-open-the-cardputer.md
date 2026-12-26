# 6. Open the Cardputer

Only the board and its battery go into the shell, without their plastic case.

> **This is the least documented step.** M5Stack does not publish a guide for opening the Cardputer Adv. What we know comes from the maker of the first box: *there are screws to remove*. The details marked **Not confirmed** below still need a second pair of eyes. If you open one, please take photos and [share them](https://github.com/BetaNow/open-story-box/issues).
>
> Opening it probably ends its warranty.

## The battery first

The Cardputer Adv has a lithium battery of 1,500 mAh. Handled gently, it is safe. Damaged, it can catch fire.

- Slide the switch to OFF, unplug the USB cable, and take the SD card out.
- Work on a clear table, without metal tools lying around.
- Do not bend, pierce, squeeze or pull the battery, and do not pull on its wires.
- If it is swollen, dented, warm, or smells sweet, **stop**. Do not charge it. Take it to a battery recycling point.

## Take the case off

1. Unplug the EXT wires and the Grove cable. Take a photo first if you did not label them.
2. Turn the Cardputer over and remove the screws of the case. *Not confirmed: their number and the size of the key. On the older Cardputer, M5Stack uses M2 screws with a 2 mm hex key.*
3. Separate the two halves slowly. If something resists, look for a screw you missed. Do not pry.
4. The small screen is connected to the Stamp module by a thin flat cable. M5Stack asks to be [very careful with this cable and its connector](https://docs.m5stack.com/en/core/Cardputer) on the older model. Disconnect it: the story box does not use this screen. *Not confirmed: the way this connector opens. If you see a small black or white bar, it lifts up before the cable slides out.*
5. Remove the front of the case and the rubber keys.
6. Keep everything else: the board, the Stamp module, the battery, the speaker. *Not confirmed: how the speaker is held. If it is on the case and not on the board, it has to come along.*

## What you should have

![The bare board, connected to the parts in the shell](images/photos/inside-wired.jpg)

*On the right: the bare board of the first box. You can see the rows of small key switches, the Stamp module in the corner, the SD card slot, and the white Grove plug.*

Two threaded brass studs stick out of the board, 41.5 mm apart. The board will be screwed to the shell through them.

## Check that it still works

Put the SD card back in, plug the EXT wires and the Grove cable in again, and slide the switch to ON. The 2″ screen must light up. Then switch off again.

Next: [Assemble](07-assemble.md)
