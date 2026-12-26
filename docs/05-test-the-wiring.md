# 5. Test the wiring

Do this **before you open the Cardputer** and before you put anything in the shell. Finding a loose wire now takes a minute. Later, it means taking the box apart.

> The test program is new and has not run on a real box yet. If a line seems wrong although everything works, please [tell us](https://github.com/BetaNow/open-story-box/issues).

## Get ready

1. Put the microSD card in your computer’s card reader. Format it in FAT32 (“MS-DOS (FAT)” on a Mac) if it is not already. This erases the card.
2. Push it into the Cardputer until it clicks.
3. Install the wiring test: see [Install the software](04-install-the-software.md).

At startup, the 2″ screen turns red, green, blue, then white. Then a list appears on both screens. A gray dot means “to do”, green means “works”, red means “problem”.

## Go through the list

| Line | What to do | If it is not green |
|---|---|---|
| **Screen** | Look at the 2″ screen: can you read the list? | Black: check `BLK` (EXT 3), then `VCC` and `GND`. Lit but empty: check `SCLK`, `MOSI`, `CS`, `DC` and `RES`. |
| **SD card** | Nothing. | Push the card in again and wait a few seconds: the test tries again by itself. Check that it is 32 GB or less and in FAT32. Unplug the screen from EXT and restart: if the card is found, a screen wire is in the wrong hole. |
| **Left**, **Right** | Press each button. | The wrong line turns green: swap the wires of holes 12 and 14. “Always pressed”: the two lugs of this button touch each other. Nothing: check its ground. |
| **Grove** | Turn the knob to the middle and wait a second. | “Swap the two Grove signal wires”: do it, at the button or at the knob. Stays gray: check the red, black and middle wires of the knob. |
| **Middle** | Press the middle button. This line starts after the Grove line. | Check its two wires. |
| **Knob** | Turn it all the way one way, then the other. | Does not reach the ends: check the ground and the resistor. |
| **Sound** | Press any button: each has its own note. | No sound: turn the knob up, and unplug the headphones. |

Turn the knob clockwise: the number must go up. If it goes down, you can leave the wires as they are. Remember it: you will tick **Reverse the volume knob** on the parents’ page.

## Both screens are black?

Read the results on the computer. With the Cardputer plugged in, open the [installation page](https://betanow.github.io/open-story-box/), click **Install the wiring test** and choose the Cardputer, then open **Logs & Console** and click **Reset Device**. Each part has a line that starts with `[TEST]`.

## All green

Install the **story box** the same way. The screen says “No stories yet”. Then switch the Cardputer off and unplug it.

Next: [Open the Cardputer](06-open-the-cardputer.md)
