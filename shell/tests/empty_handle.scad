// The handle in place touches neither the body, the bottom, the components nor the slider, wherever
// the slider is in its travel and its play.
include <../lib/all.scad>

intersection() {
    handle();
    union() {
        full_body(); bottom(); ghost_parts(); ghost_ext_wires();
        for (p = [-1, 1]) translate([0, 0.2, 0]) slider(p, 1);
    }
}
// the body blocks do not get in the slider's way either, at its lowest or its highest
intersection() {
    full_body();
    for (p = [-1, 1]) for (a = [-1, 1]) translate([0, 0.2, 0]) slider(p, a);
}
