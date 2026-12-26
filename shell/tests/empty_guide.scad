// The slider slides from one stop to the other without touching the bottom, resting in its groove or fully lifted.
include <../lib/all.scad>

m = slider_travel / 2 - 0.01;
intersection() {
    bottom();
    union() for (i = [0 : 8]) for (s = [-1, 0, 1]) slider_at(-m + i * m / 4, s * (vertical_clearance - contact));
}
