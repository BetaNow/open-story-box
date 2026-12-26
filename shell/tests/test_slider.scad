// The slider, printed inside the bottom and captive: a cap over the switch knob, a
// stem sliding in a slot of the bottom, a V tongue above and a wide tab below.
include <../lib/all.scad>

half = fork_gap / 2 + cap_wall;
// --- the switch knob is where it was measured (A and D, from the right edge of the bottom) ---
if (slider_offset_x == 0) {
    assert(abs(bottom_right_edge - (switch_point[0] - switch_travel / 2) - 33) <= 0.01, "at off, the fork is not at measurement A");
    assert(abs(switch_travel - 2) <= 0.01, "the slider travel is not measurement D");
}
// --- the fork ---
assert(fork_gap >= switch_knob_width + 0.3, "fork too tight around the switch knob");
assert(cap_wall_bottom >= board_top_z + 0.2, "the fork walls touch the board");
assert(switch_point[0] + switch_travel / 2 + half + 0.5 <= stamp_block[0][0], "the fork touches the Stamp module");
// the fork walls stay away from the switch case (root of the knob)
assert(cap_wall_y[0] - switch_knob_root_y >= 0.6, "the fork walls rub against the switch case");
// they hold the knob well: 1 mm along it, 0.8 mm in height even with the fork raised
assert(min(cap_wall_y[1], switch_knob_tip_y) - max(cap_wall_y[0], switch_knob_root_y) >= 1, "the fork walls hold too little of the knob (length)");
assert(switch_knob_top - (cap_wall_bottom + cap_chamfer) >= 0.8, "the fork walls hold too little of the knob (height)");
assert(slider_top - cap_ceiling >= 2, "cap ceiling too thin");
// the switch is flat on the board: its knob cannot be more than 2 mm above it
assert(switch_knob_top - board_top_z >= 1 && switch_knob_top - board_top_z <= 2, "impossible knob height: the switch is soldered flat on the board");
// wherever the knob is in height (14.5 or 15 measured, or higher), it goes into the
// cap without touching the ceiling, and the walls hold it over at least 0.8 mm
for (c = [switch_knob_top, 15, 16, 17]) {
    assert(c + 0.4 <= cap_ceiling, str("the knob touches the cap ceiling at C = ", c));
    assert(c - max(c - switch_knob_height, cap_wall_bottom + cap_chamfer) >= 0.79, str("the cap does not hold enough of the knob at C = ", c));
}
// the cap is closed in front of the knob, without sticking out past the board edge (the EXT connectors are there)
assert(cap_front_wall >= 0.8, "cap wall too thin in front of the knob");
assert(cap_wall_y[1] - switch_knob_tip_y >= 0.4, "the end of the knob rubs inside the cap");
assert(cap_wall_y[1] + cap_front_wall <= board_y1 - 0.2, "the cap sticks out past the board edge");
assert(cap_chamfer >= 0.2, "no lead-in chamfer on the fork walls");
// resting in its groove it drops by vertical_clearance: the cap stays above the board; lifted, it keeps the knob
assert(cap_wall_bottom - vertical_clearance >= board_top_z + 0.2, "resting, the slider touches the board");
assert(switch_knob_top - (cap_wall_bottom + cap_chamfer) - vertical_clearance >= 0.45, "lifted, the slider would let go of the knob");
// --- travel: the slot lets the switch reach the end, even if the slider tilts a little ---
spare_travel = slot_size[0] - stem[0] - (switch_travel + fork_gap - switch_knob_width);
assert(spare_travel >= 0.5 && spare_travel <= 1, "the slider travel is not the switch travel");
// --- the stem in the slot ---
assert(slide_clearance >= 0.2 && slide_clearance <= 0.35, "slider clearance: under 0.2 mm it fuses to the bottom, over 0.35 it wobbles");
assert(vertical_clearance >= 0.3 && vertical_clearance <= 0.4, "vertical slider clearance: between 0.3 and 0.4 mm");
assert(stem[0] >= 10 && guide_top - groove_depth - tab_recess_depth >= 6, "the stem is not guided enough: the slider would wobble");
assert(min(guide_wall) >= 2, "slide guide walls too thin");
assert(guide_wall[1] - groove_depth >= 1.2, "the groove leaves too thin an edge");
assert(guide_min[0] - ext_block[1][0] >= 0.9, "slide guide against the EXT connectors");
assert(guide_min[1] >= board_y1 + 0.3, "slide guide under the Cardputer board");
// --- captive: neither the tongue nor the tab goes through the slot ---
assert(slider_tongue[1] - slot_size[1] >= 2 && 2 * tab_half[1] - slot_size[1] >= 3, "the slider can come out of its slot");
// --- the tab, under the bottom: resting on the build plate, it never sticks out below ---
opening = tab_recess_max - tab_recess_min;
assert(vertical_clearance < foot_recess_depth && 2 - foot_recess_depth - vertical_clearance >= 0.15, "lowered, the slider tab would touch the table (the feet stick out 0.5 mm)");
assert(2 * tab_half[0] >= 12 && 2 * tab_half[1] >= 9, "slider tab too small for a finger");
assert(tab_straight >= 1, "side of the slider tab too low for a finger");
assert(max((opening - slot_size) / 2) <= tab_recess_depth + 0.001, "recess sides steeper than 45°: it would need supports");
// it has room to travel in the recess, with room for a finger on each side
assert(opening[0] / 2 - tab_half[0] - slider_travel / 2 >= 2.5 && opening[1] / 2 - tab_half[1] >= 1.5, "no room to move the tab inside the recess");
assert(plinth_top - tab_recess_depth >= 0.8, "recess ceiling too thin");
assert(plinth_wall * sin(45) >= 1.2, "recess wall too thin");
// the recess stays away from the screw heads sunk in the bottom
for (p = pillars) let (d = p - guide_center, r = recess_radius)
    assert(norm([max(abs(d[0]) - opening[0] / 2 + r, 0), max(abs(d[1]) - opening[1] / 2 + r, 0)]) - r - screw_head_d / 2 >= 1.2, "the recess is too close to a screw");
// --- under the body stop: printed bodies depend on it ---
assert(body_stop_center == [35.39, 44.7] && body_stop_z == 22, "the body stop has moved: printed bodies depend on it");
assert(body_stop_z - slider_top - vertical_clearance >= 0, "lifted, the slider would push on the body stop");
