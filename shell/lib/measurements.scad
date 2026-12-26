// Dimensions of the bought parts, in mm, measured with calipers unless noted.
// Do not change without a new measurement.

// --- Bare Cardputer Adv -----------------------------------------------------
// Positions: x from the left edge, y from the TOP edge (switch side),
// heights from the underside of the battery, keys up.
bare_board = [83, 54];
bare_board_underside = 6.8;           // underside of the circuit board
bare_board_thickness = 1.6;         // circuit board (usual value, not measured)
bare_keys_top = 9.5;                 // top of the keys
bare_stamp_top = 17.5;             // top of the Stamp module (top right corner)
bare_stamp = [27, 30];              // Stamp module footprint from the top right corner (estimated from a photo)
bare_holes = [[13, 18], [54.5, 18]];  // 2 holes, 41.5 mm apart: read from the official model (ref/, axes at -29 and 12.5). Calipers read
                                  // 41; a bottom at 41 and then one at 42 each missed by half a millimeter
bare_insert = [3.8, 3];              // M2 threaded brass insert: diameter, height above the board
bare_battery_margins = [4.5, 4.5, 22, 2];   // left, right, top, bottom
bare_battery_thickness = 6;               // 603075 LiPo
bare_usbc = [10.6, 15.5];           // USB-C (Stamp module): from the top (STL), height (2 below the Stamp)
bare_jack = [10.6, 4.3];            // headphone jack, under the board, under the USB-C
bare_grove_y = 3;                   // Grove port, left edge, from the top
bare_ext_x = 42;                    // center of the EXT port from the left edge
bare_ext_z = [2.4, 8.4];            // EXT connectors, under the board
bare_switch = [35, 2, 10];           // switch at off: from the right edge, setback from the edge, top of the knob
m2_screw_length = 10;
// Switch measured on the printed bottom, Cardputer screwed on, from the EDGES OF THE BOTTOM PLATE
// (measurements A to D).
// C: also read as 12.5, which is 15 mm from the underside if taken from inside the bottom
// (2.5 mm thick). Another reading gave 14.5, and a photo of the bare Cardputer shows a flat
// switch on the board (knob about 1.5 mm above it). 14.5 is kept; the fork works
// from 12 to 16 mm, so at 12.5 too. (Readings of 18 and 21.5 were rejected.)
switch_measure_a = 33;                  // middle of the knob, at OFF, to the right edge of the bottom
switch_measure_knob_top = 14.5;    // C: underside of the bottom to the top of the small knob
switch_measure_d = 2;                   // travel of the knob between off and on
m2_screw_head = [3.8, 1.6];

// Official STL of the Cardputer (ref/Cardputer-Adv.stl), for the ghost only: z of its back face.
stl_back_z = -9;
// Switch: values for the small sliding knob.
switch_travel = switch_measure_d; // distance between off and on (measurement D)
switch_knob_width = 1.5;            // width of the small sliding knob (measured)
switch_knob_length = 2.0;              // it sticks out 2 mm toward the edge
switch_knob_height = 1.5;              // thickness of the knob
switch_on_direction = 1;         // +1: "on" when pushed to the right (seen from the front)

// --- Connected plugs ---------------------------------------------------------
grove_overhang = 7.5;   // the Grove plug sticks out past the left edge
ext_holder = 3.5;         // black EXT port holder past the edge (photo)
ext_connector_length = 14;          // length of the Dupont connectors

// --- DFR0664 screen ------------------------------------------------------------
screen_board = [35.7, 60, 1.0];    // width, length, thickness of the circuit board (datasheet)
screen_thickness = 3.8;            // board + glass
screen_wires = 2.1;                 // wires soldered under the board
screen_image = [30.6, 40.8];       // lit image (datasheet)
screen_hole_spacing = [31.7, 56]; // between the mounting holes (datasheet)
screen_hole_d = 2;
screen_glass_margin = 4.4;          // the glass stops 4.4 mm from the short sides

// --- Snap-in arcade buttons ----------------------------------------------------
button_rim_d = 26.8;
button_rim_h = 7.7;     // above the face
button_body_d = 23.5;
button_length = 36;      // under the rim, soldered wires included

// --- Piher PC16 potentiometer --------------------------------------------------
pot_body = 16;
pot_body_h = 10;          // body height (estimated)
pot_lugs_h = 6;          // length of the lugs under the body (estimated)
pot_thread_d = 9.6;
pot_thread_length = 6;          // thread above the body seat: 5 to 6 mm (measured on test piece E1: it stops
pot_thread_min = 5;        // 0 to 1 mm below the top of a 6 mm face); 9.4 was the total length of the bushing
pot_nut_flats = 13.9;
pot_nut_thickness = 2.3;
pot_shaft_d = 5.9;
pot_shaft_flat = 4.9;       // width at the flat, if the shaft has one

// --- Hardware ----------------------------------------------------------------------
insert_length = 4;
insert_hole_d = 4.2;
screw_max_length = 16;
screw_clearance_d = 3.4;
screw_head_d = 6.2;          // counterbore for the M3 socket head
screw_head_h = 3.2;
