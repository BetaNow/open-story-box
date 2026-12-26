// The slider cap holds the switch knob on four sides: pushed 1 mm left, right or
// toward the handle, or 4 mm up, the knob meets a wall each time.
include <../lib/all.scad>

union() for (v = [[-1, 0, 0], [1, 0, 0], [0, 1, 0], [0, 0, 4]]) let (n = search(1, [for (c = v) abs(c)])[0])
    translate([v[0], v[1], v[2] / 4] * 8) intersection() { slider(0); translate(v) ghost_switch_knob(0); }
