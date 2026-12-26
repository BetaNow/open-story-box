// A stop on the bottom runs along the left edge of the board, at its height: in a fall,
// the board rests against it instead of bending its two posts.
include <../lib/all.scad>

intersection() {
    bottom();
    translate([board_x0 - 1.2, board_y0 + 8, board_bottom_z]) cube([0.8, 20, bare_board_thickness - 0.2]);
}
