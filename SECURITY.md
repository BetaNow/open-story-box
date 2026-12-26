# Security

## Report a problem

Please do not describe a security problem in a public issue. Use GitHub’s private form instead: **Security** tab → **Report a vulnerability**. If you cannot see it, open an issue that only says “I have a security report”, without details.

This is a hobby project run in spare time. Expect an answer within two weeks, not within a day. Only the latest version gets fixes.

## What the box protects, and what it does not

It helps to know this before you use it:

- **The parents’ page has no password.** While the box’s WiFi is open, anyone on your home WiFi can open the page, add or delete stories, and change the settings. The WiFi closes by itself after 25 minutes without use, and only someone who can press the buttons can open it.
- **The page is not encrypted** (`http://`, not `https://`). Do not use the box on a public or shared WiFi.
- **Updates are not signed.** The box accepts any valid program sent from the page. Only use files from the [releases](https://github.com/BetaNow/open-story-box/releases), and compare their checksum with `SHA256SUMS.txt`.
- **The WiFi password is stored in the box**, not encrypted. Before you give or throw a box away, install the program again and choose to erase the device.
- **During the first setup**, the box opens its own WiFi with a new random password, shown only on its screen.
- **The box sends nothing to the Internet.** It has no account and no statistics. The parents’ browser downloads the voice from Hugging Face and jsDelivr; the titles are not sent.

Problems with the battery, the shell or small parts are safety problems too. They may be reported in a normal issue. Please say so in the title.
