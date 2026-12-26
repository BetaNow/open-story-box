# 4. Install the software

There are two programs: the **wiring test**, then the **story box**. Start with the test. You install both the same way, and you can switch from one to the other as often as you like.

## The easy way: from your browser

You need a computer with Chrome, Edge or Firefox, and a USB-C cable that carries data.

1. Slide the Cardputer’s switch to ON and plug it into the computer.
2. Open the [installation page](https://betanow.github.io/open-story-box/).
3. Click **Install the wiring test**.
4. Choose the Cardputer in the list. Its name often contains “USB JTAG” or “usbmodem”.
5. Follow the messages, and wait for the end: about a minute.

**Not in the list?** Try another cable first: many only charge. Then use the download mode of the Cardputer:

1. Unplug it and slide its switch to OFF.
2. Hold the **G0** button, plug the cable in while holding, then let go. The screen stays black: this is normal.
3. Start again at step 3 above.
4. When it is done, unplug, slide the switch to ON, and plug it back in.

## The other way: with PlatformIO

Use this if you changed the program, or if the page does not work for you.

1. Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html), and Python 3.
2. Download this project and open a terminal in its folder.
3. Plug the Cardputer in, then run the line you need.

The wiring test:

```bash
pio run -d tools/wiring-test -t upload
```

The story box:

```bash
pio run -d firmware -e cardputer -t upload
```

## Later updates

Once the box is closed and working, you do not need a cable. Download the **update file** from the [releases](https://github.com/BetaNow/open-story-box/releases), then on the parents’ page open Settings → **Update the box**. Stories and settings are kept.

Next: [Test the wiring](05-test-the-wiring.md)
