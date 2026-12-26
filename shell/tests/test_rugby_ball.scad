// The rugby ball used as a volume knob.
include <../lib/all.scad>
model = "rugby";

// the seams are printable (3 nozzle passes) and stay within the thickness of the ball
assert(rugby_seam_width >= 1.2 && rugby_seam_depth >= 0.6, "seams too thin to print");
// the knob hides the nut recess, even at its base
assert(nut_recess_d <= rugby_ball_width - 2, "the knob does not hide the nut recess");
