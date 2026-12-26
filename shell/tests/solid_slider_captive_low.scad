// Captive: pushed down 0.15 mm past its play, the slider rests in its groove.
include <../lib/all.scad>

intersection() { bottom(); slider_at(0, -vertical_clearance - 0.15); }
