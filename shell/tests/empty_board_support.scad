// The board rests on the bottom support over its WHOLE width, and on both sides: the support band just under
// the board is completely filled by the bottom.
include <../lib/all.scad>

z = board_bottom_z - contact - 0.3;
difference() {
    union() {
        translate([board_x0 + 0.05, board_y0 + 0.05, z]) cube([bare_board[0] - 0.1, 0.9, 0.25]);
        for (x = [board_x0 + 0.05, cardputer_max[0] - 1.25]) translate([x, board_y0 + 0.05, z]) cube([1.2, 20, 0.25]);
    }
    bottom();
}
