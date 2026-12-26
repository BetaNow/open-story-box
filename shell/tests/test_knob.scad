// The volume knob: the shaft bore does not break through the top
// (at least 1.5 mm of plastic above the end of the cut shaft).
include <../lib/all.scad>

assert(knob_bore_top + 1.5 <= knob_top, "the shaft bore breaks through the top of the knob: reduce shaft_kept");
// enough shaft inside the knob to glue it
assert(shaft_kept >= 4, "not enough shaft in the knob to glue it");
// the seams are printable (3 nozzle passes) and stay within the thickness of the ball
assert(seam_width >= 1.2 && seam_depth >= 0.6, "seams too thin to print");
// the knob hides the nut recess, even at its base
assert(knob_width * pow(1 - pow(nut_recess_d / knob_length, 2), knob_pointiness) > 0 && nut_recess_d <= knob_width - 2, "the knob does not hide the nut recess");
