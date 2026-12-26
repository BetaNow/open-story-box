// The volume knob, glued on the shaft, turns all the way round without touching the face, the
// screen, the button rims, the nut or the thread. (In place it touches only the shaft, in its bore.)
include <../lib/all.scad>

module turned(a) translate([pot_center[0], pot_center[1], 0]) rotate(a) translate([-pot_center[0], -pot_center[1], 0]) children();

intersection() {
    for (a = [0 : 15 : 345]) turned(a) knob();
    union() { full_body(); ghost_parts(); }
}
