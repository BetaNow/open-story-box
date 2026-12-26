// ============================================================================
// SHELL SETTINGS: the only file to edit.
// Change a value, save, then run:  bash shell/export.sh
// All lengths are in millimeters.
// ============================================================================

// --- The model -------------------------------------------------------------------
model = "classic";              // "classic", "rugby", "football" or "space"

// --- The name, written between the screen and the buttons ----------------------------
// (or put it in the file shell/child_name.txt, which git never records)
child_name = "";                // write the name between the quotes; empty: no name
name_size = 14;                 // letter height
font = "Nunito:style=ExtraBold";
// Nunito ships with the project, so there is nothing to install.
use <../tools/fonts/Nunito[wght].ttf>

// --- The two words engraved under the box, next to the switch slider -----------------------------
label_on = "ON";
label_off = "OFF";

// --- The box -------------------------------------------------------------------
box_height = 40;                // total thickness, lying on the table
box_width = 120;                // left to right, as the child sees it
box_depth = 128;                // from the child toward the handle (handle not included)
wall_thickness = 3;             // the sides
face_thickness = 3;             // the top
bottom_thickness = 2.5;         // the screwed bottom

// --- The rounded edges -----------------------------------------------------------
corner_radius = 10;             // radius at the middle of the corners, seen from above
corner_smoothing = 3;           // 2 = ordinary rounding, 3 = continuous curvature
edge_radius_top = 3;            // edge between the top and the sides
edge_radius_bottom = 2;         // edge between the underside and the sides

// --- The decoration --------------------------------------------------------------
inlay_depth = 0.6;              // depth of the second color in the face (3 layers of 0.2)
line_width = 1.2;               // width of the lines
grass_stripes = false;          // Rugby only: stripes in a second green (one more color to print)

// --- Print clearances: adjust after the test pieces -------------------------------
button_clearance = 0.3;         // button holes = 23.5 + this. Button too tight: increase
clip_thickness = 1.4;           // face thickness where the buttons clip in
pot_clearance = 0.4;            // volume hole = 9.6 + this
nut_clearance = 1.5;            // round nut recess = width of the nut across corners (16 mm) + this. Nut does not go in: increase
peg_clearance = 0.2;            // screen pegs = 2 - this. Screen does not go on: increase
window_margin = 0.3;            // the window is larger than the image by this margin on each side
image_offset_pins = 7;          // distance between the screen edge on the pin side and the image
image_offset_left = 3;          // distance between the left edge of the screen and the image
ext_connector_room = 23;        // free room in front of the top edge of the Cardputer
shaft_shape = "round";          // volume shaft: "round" or "D" (with a flat side)
shaft_clearance = 0.1;          // knob bore = shaft + this
shaft_kept = 5;                 // shaft length kept above the thread (cut the shaft to 5 mm)
handle_clearance = 0.2;         // clearance around the handle legs, on each side. Too hard to push in: increase
slide_clearance = 0.25;         // slider clearance in its slot, on each side. It is printed inside the bottom: if it stays fused, use 0.30; too loose, 0.20
slider_offset_x = 0;            // moves the fork right (+) or left (-), in mm
foot_recess_depth = 1.5;        // foot recesses: thickness of the feet (2 mm) minus 0.5 mm

// --- Display -------------------------------------------------------------------
show_ghosts = true;             // shows the parts you buy as transparent ghosts
board_stl = "";                 // optional: your copy of M5Stack's 3D model of the board, for the preview
$fn = 64;                       // circle resolution
