// The decoration is a closed solid, with a very long name and without any name.
// (Classic without a name has no decoration at all: only its body is drawn here.)
include <../lib/all.scad>

body_inlay("MAXIMILIENNE");
translate([125, 0, 0]) if (has_inlay("")) body_inlay(""); else body("");
