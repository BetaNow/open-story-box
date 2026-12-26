// Details of the underside: readable labels (neither under a foot nor in a recess),
// feet sunk deep enough, wire guides outside the clip zone of the buttons.
include <../lib/all.scad>

recess = [tab_recess_min, tab_recess_max];
for (e = label_rects) {
    assert(rect_gap(e, recess) >= 1, "a label falls in the slider recess");
    for (f = feet) assert(circle_rect_gap(f, foot_d / 2, e) >= 1, "a label falls under a foot");
}
// a 2 mm foot sticks out only about 0.5 mm: a child cannot get hold of it
assert(foot_recess_depth >= 1.5, "foot recesses too shallow");
assert(bottom_thickness - foot_recess_depth >= 0.8, "bottom too thin under the feet");
for (f = feet) assert(rect_gap([f - [foot_d / 2, foot_d / 2], f + [foot_d / 2, foot_d / 2]], recess) >= 1,
                        "a foot falls in the slider recess");
for (p = wire_guides) for (b = button_centers)
    assert(norm(p - b) - button_counterbore_d / 2 - 5.5 >= 1, "a wire guide is in the clip zone of a button");
