// The slider, over its whole travel, resting or fully lifted, touches neither the body, the bottom, the components nor
// the switch knob (which moves with it).
include <../lib/all.scad>

for (p = [-1 : 0.25 : 1]) for (a = [-1, 1]) intersection() {
    slider(p, a);
    union() { full_body(); bottom(); ghost_parts(); ghost_switch_knob(p); }
}
