// The volume knob, on the shaft, touches neither the face, the nut nor the thread.
include <../lib/all.scad>

intersection() {
    knob();
    union() { full_body(); ghost_parts(); }
}
