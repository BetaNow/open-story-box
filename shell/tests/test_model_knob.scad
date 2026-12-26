// The volume knob of each model: well glued, no hole through its top, and never past the edge of the box.
include <../lib/all.scad>

assert(knob_bore_top + 1.5 <= knob_top, "the shaft bore breaks through the top of the knob: reduce shaft_kept");
assert(shaft_kept >= 4, "not enough shaft in the knob to glue it");
assert(knob_sweep + 1 <= box_width / 2 - abs(pot_center[0]), "the turning knob sticks out past the side of the box");
