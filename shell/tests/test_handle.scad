// The handle: at mid-height of the box, enough room for a hand, and firmly held.
include <../lib/all.scad>

assert(abs(handle_z - box_height / 2) < 0.01, "the handle is not at mid-height");
assert(handle_bar_gap >= 15 && handle_spacing - 2 * handle_flare[0] >= 50, "hand opening too small");
assert(handle_reach - handle_bar_gap - handle_tube >= 8, "the posts do not stick out past the bar");
grip_depth = box_depth / 2 - handle_block_y;
assert(grip_depth >= 11, "the handle legs do not go far enough into the box");
assert(handle_screw_y - handle_block_y - screw_clearance_d / 2 >= 3, "the screw is too close to the end of the leg: it would split");
assert(handle_block_wall >= 3, "handle blocks too thin");
// M3 screws of 12 or 16 mm: at least 5 mm in the block, without bottoming out
for (v = [12, 16]) {
    in_block = v - handle_screw_seat - handle_clearance;
    assert(in_block >= 5, str("a ", v, " mm screw does not bite enough"));
    assert(handle_z + handle_tube / 2 + handle_clearance + in_block <= handle_screw_top, str("a ", v, " mm screw hits the bottom of its hole"));
}
assert(box_height - handle_screw_top >= 3, "the screw hole comes too close to the top of the face");
assert(handle_block_y - (guide_center[1] + slider_tongue[1] / 2 + slide_clearance) >= 0.8, "handle blocks too close to the slider");
