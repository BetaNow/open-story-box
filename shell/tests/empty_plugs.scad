// In place, flush with the underside, the plug does not touch the bottom.
include <../lib/all.scad>

intersection() { bottom(); for (p = pillars) translate([p[0], p[1], 0]) plug(); }
