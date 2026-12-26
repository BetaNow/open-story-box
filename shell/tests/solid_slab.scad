// A slab of the box's size, rounded top and bottom, must be a closed solid.
include <../lib/all.scad>

slab(120, 128, 40, 10, 3, round_top = 3, round_bottom = 2);
