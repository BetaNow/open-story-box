// Test pieces: chunks CUT OUT of the real parts (never redrawn),
// to check the fits with 20 to 40 minutes of printing. Box coordinates.

// Cutting box of the E3 bottom (box coordinates): from the left board stop and
// below the battery tray, to the edges on the handle side and on the right.
test_e3_bottom_box = [[board_x0 - board_stop_clearance - 5, battery_block[0][1] - 1 - battery_rim_thickness - 1.5, -1], [60, 64, 19]];

// E9: just enough of the bottom to try the slider printed inside it, the spacing of the two screws and the support,
// without printing the whole bottom: the guide, the two posts, the right side and part of the bottom support.
module test_e9_area() {
    y0 = board_y0 - board_support_clearance - board_support_lip - 1;
    difference() {
        union() {
            translate([20.5, 16.5]) square([36.5, 36.5]);                                            // from the right post to the guide
            translate([cardputer_holes[0][0] - 5, 16.5]) square([30, 7.5]);                         // up to the left post
            translate([49, y0]) square([8, 40]);                                                    // along the right side
            translate([-28, y0]) square([85, 8]);                                                   // the bottom support, over the whole width
            translate([cardputer_holes[0][0] - 5, y0]) square([8, 36]);                             // toward the support
        }
        translate([33, 24.5]) square([15, 12]);
    }
}

module test_piece(name) {
    if (name == "e1")            // face: ◀ button (1.4 mm clips) and volume (nut, sleeve)
        intersection() { full_body(); translate([-56, -52, pot_boss_bottom - 9]) cube([40, 74, 20]); }
    else if (name == "e2")       // screen: window and 4 pegs
        intersection() { full_body(); translate([-22, screen_board_min[1] - 3, screen_board_min[2] - 3]) cube([44, screen_board[1] + 6, 10]); }
    else if (name == "e3_body")   // right wall on the handle side: USB-C, grille, headphone jack, without the top
        intersection() { full_body(with_stop = false); translate([15, 5, -1]) cube([50, 65, 31]); }
    else if (name == "e3_bottom")  // the bottom on the handle side: 2 posts, battery tray, slot, stop
        intersection() { bottom(); translate(test_e3_bottom_box[0]) cube(test_e3_bottom_box[1] - test_e3_bottom_box[0]); }
    else if (name == "e5")       // one pillar and its piece of face, for the insert and the screw
        let (p = pillars[2]) intersection() { full_body(); translate([p[0] - 8, p[1] - 8, -1]) cube([16, 16, 45]); }
    else if (name == "e9")       // the slider in its guide, the posts and the board support
        intersection() { bottom_with_slider(); translate([0, 0, -1]) linear_extrude(30) test_e9_area(); }
    else if (name == "e7")       // one handle block and its piece of wall, to try the leg and its screw
        intersection() { full_body(); translate([-handle_spacing / 2 - 10, handle_block_y - 2, handle_block_bottom - 1]) cube([20, 18, box_height]); }
    else assert(false, str("unknown test piece: ", name));
}
