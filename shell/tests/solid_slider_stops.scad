// The slot stops the slider at both ends: 0.3 mm further, the stem hits the bottom.
include <../lib/all.scad>

intersection() { bottom(); union() for (s = [-1, 1]) slider_at(s * (slider_travel / 2 + 0.3)); }
