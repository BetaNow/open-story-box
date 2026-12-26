// Fitting the Cardputer with the EXT and Grove plugs connected: it moves in tilted, front under the slider
// arm, the switch knob enters the cap, then the rear folds down onto the support. It hits nothing.
include <../lib/all.scad>

module board_posed(e) translate([0, board_insertion_pivot[0] + e[0], board_insertion_pivot[1] + e[1]]) rotate([-e[2], 0, 0])
    translate([0, -board_insertion_pivot[0], -board_insertion_pivot[1]]) children();
n = 3;   // intermediate steps
intersection() {
    union() { bottom(); slider(1); }
    union() for (i = [0 : len(board_insertion) - 2]) for (j = [0 : n]) board_posed(board_insertion[i] + (board_insertion[i + 1] - board_insertion[i]) * j / n) {
        ghost_cardputer();
        ghost_switch_knob(1);
        block(ext_block);
        block(grove_block);
        block([[ext_block[0][0], board_y1 - 7, battery_z + bare_ext_z[0]], [ext_block[1][0], board_y1, board_bottom_z]]);   // the EXT port, under the board
    }
}
