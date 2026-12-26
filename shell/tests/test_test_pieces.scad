// The E3 bottom test piece holds in full everything it must check: the
// battery tray, the board stop, the posts, the slider guide. E9 has its
// own test (empty_test_e9.scad).
include <../lib/all.scad>

e = test_e3_bottom_box;
function inside(r) = r[0][0] >= e[0][0] && r[0][1] >= e[0][1] && r[1][0] <= e[1][0] && r[1][1] <= e[1][1];

m = 1 + battery_rim_thickness;
assert(inside([[battery_block[0][0] - m, battery_block[0][1] - m], [battery_block[1][0] + m, battery_block[1][1] + m]]),
       "E3 bottom cuts the battery tray");
assert(inside([[board_x0 - board_stop_clearance - 4, board_stop_y[0]], [board_x0, board_stop_y[1]]]), "E3 bottom cuts the board stop");
for (t = cardputer_holes)
    assert(inside([t - [post_d / 2 + post_fillet, post_d / 2 + post_fillet], t + [post_d / 2 + post_fillet, post_d / 2 + post_fillet]]),
           "E3 bottom cuts a post");
assert(inside([tab_recess_min, tab_recess_max]), "E3 bottom cuts the slider slot");
assert(inside([guide_min, guide_max]), "E3 bottom cuts the slide guide");
assert(e[1][0] - e[0][0] <= 100 && e[1][1] - e[0][1] <= 100, "E3 bottom is too large for a test piece");

