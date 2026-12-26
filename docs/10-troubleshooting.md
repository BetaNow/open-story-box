# 10. Troubleshooting

Start with the simple things: is the button under the box on **ON**? Is the battery charged? Press ● once and wait two seconds.

## The box

| What you see | What to do |
|---|---|
| **Black screen, no sound** | Charge it for a few hours with the switch on ON. Still nothing: with the box open, check that the slider really moves the small switch of the board. |
| **Black screen, but there is sound** | The `BLK`, `VCC` or `GND` wire of the screen. Install the [wiring test](05-test-the-wiring.md). |
| **Lit but white or empty screen** | One of `SCLK`, `MOSI`, `CS`, `DC`, `RES` is loose or in the wrong hole. |
| **It does not charge** | Slide the switch to **ON**: M5Stack’s documentation says the Cardputer Adv charges in this position. Then try another cable and another charger. |
| **SD card not found** | The card is inside the box. Take it out and check it in a computer: 32 GB or less, FAT32. If it is fine, a loose screen wire can also block the card, because they share two wires. |
| **◀ and ▶ are swapped** | Swap the wires of EXT 12 and 14. |
| **Turning the knob right makes it quieter** | Parents’ page → Settings → **Reverse the volume knob**. |
| **The volume jumps or stays low** | The knob is not connected properly: the box then plays at a careful volume on purpose. Check its three wires. |
| **● does nothing, but the volume changes when you press it** | The two signal wires of the Grove cable are swapped. Install the wiring test: it says so. |
| **It is not loud enough** | Raise **Maximum volume** in the settings, and unplug the headphones: a plug cuts the speaker off. |
| **It sleeps too soon** | It never sleeps during a story. In the list, it sleeps after 30 minutes. ● wakes it up where you left off. |

## WiFi and the parents’ page

| What you see | What to do |
|---|---|
| **The page does not open** | The box’s WiFi is off most of the time. Press ● once, then hold ● for 5 seconds, and wait for **Open the page**. |
| **`story-box.local` does not work** | Use the square on the screen instead: it contains the box’s address. Some phones and networks do not know `.local` names. |
| **“Password not accepted”** | Type your WiFi password again. Capital letters count. |
| **“Connection failed”** | Move closer to the router. The box only uses 2.4 GHz WiFi, not 5 GHz. |
| **The voice cannot be prepared** | The computer needs the Internet to download it. Your story is on the box anyway: make its announcement later. |
| **A story is refused** | Only MP3 files work. Convert the others first. |

## Installing the software

| What you see | What to do |
|---|---|
| **The Cardputer is not in the list** | Another cable, another port, then the [download mode](04-install-the-software.md). |
| **The installation stops** | Close every other program that uses the port, such as another tab of the installation page, and start again. |
| **It worked, then nothing on the screen** | After the download mode, unplug the Cardputer, slide its switch to ON and plug it back in. |

## Read what the box says

The box writes a log on its USB port. Plug it into a computer and open the console of the [installation page](https://betanow.github.io/open-story-box/), or run:

```bash
pio device monitor -d firmware
```

Lines that start with `[SD]`, `[SOUND]` or `[SETTINGS]` often name the problem.

## Still stuck?

[Open an issue](https://github.com/BetaNow/open-story-box/issues). Say which model you built, which step you are at, and what the wiring test shows. Add photos of the wiring. **Hide any child’s name and your WiFi name** before you post them.

> **Stop at once** if the battery is swollen, if the box smells, or if it becomes hot. Switch it off, unplug it, and put it outside, away from anything that burns.
