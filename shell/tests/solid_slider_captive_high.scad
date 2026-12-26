// Captive: pulled up 0.1 mm past its play, the slider hits the underside of the slot. It cannot
// fall out when the bottom is turned over.
include <../lib/all.scad>

intersection() { bottom(); slider_at(0, vertical_clearance + 0.1); }
