// Accented letters are drawn properly in the chosen font (no font warning).
include <../lib/all.scad>

linear_extrude(1) name_2d("ÉÀÎÖ");  // check-release: allow
