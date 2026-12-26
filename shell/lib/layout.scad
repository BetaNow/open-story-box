// Layout: the position of every part, computed in one place only.
// Box coordinates: origin at the center of the footprint, Z = 0 under the bottom,
// X to the right (as the child sees it), Y toward the handle, Z up.

// Intended resting faces (a part sitting on another) are set back by "contact"
// so that the collision tests do not count them.
contact = 0.05;

// --- The box ---------------------------------------------------------------------
inner_min = [-box_width / 2 + wall_thickness, -box_depth / 2 + wall_thickness, bottom_thickness];
inner_max = [box_width / 2 - wall_thickness, box_depth / 2 - wall_thickness, box_height - face_thickness];
face_underside = box_height - face_thickness;
handle_reach = 38;                     // the posts stick out 10 mm past the bar, like real goal posts

// --- The bare Cardputer: battery underneath on foam, keys up,
// right edge against the right wall, top edge (switch, EXT) toward the handle.
battery_foam = 2;
cardputer_wall_clearance = 0.7;                  // between the right edge of the board and the wall
battery_z = inner_min[2] + battery_foam;                  // underside of the battery
board_x0 = inner_max[0] - cardputer_wall_clearance - bare_board[0];   // left edge
board_y1 = inner_max[1] - ext_connector_room;                    // top edge
board_y0 = board_y1 - bare_board[1];                                 // bottom edge
board_bottom_z = battery_z + bare_board_underside;
board_top_z = board_bottom_z + bare_board_thickness;
cardputer_min = [board_x0, board_y0, battery_z];
cardputer_max = [board_x0 + bare_board[0], board_y1, battery_z + bare_stamp_top];
battery_block = [[board_x0 + bare_battery_margins[0], board_y0 + bare_battery_margins[3], battery_z],
                 [cardputer_max[0] - bare_battery_margins[1], board_y1 - bare_battery_margins[2], battery_z + bare_battery_thickness]];
stamp_block = [[cardputer_max[0] - bare_stamp[0], board_y1 - bare_stamp[1], board_top_z], [cardputer_max[0], board_y1, battery_z + bare_stamp_top]];
cardputer_holes = [for (t = bare_holes) [board_x0 + t[0], board_y1 - t[1]]];
post_d = 5;
pilot_hole_d = 1.7;
right_screw_play = [-0.5, 0.25];              // the right screw's pilot hole is slightly oval: it accepts a spacing from 41 to 41.75 mm
right_post_x_min = 25.3;                // the EXT port, under the board, passes just left of the right post
screw_bite = m2_screw_length - bare_insert[1] - bare_board_thickness;   // screw length inside the post
// from STL coordinates to box coordinates, for the STL ghost only
cardputer_center = [(cardputer_min[0] + cardputer_max[0]) / 2, (board_y0 + board_y1) / 2, battery_z - stl_back_z];

// --- Connected plugs (solid volumes, with 0.5 to 1 mm of margin) -----------------
ext_center_x = board_x0 + bare_ext_x;
ext_block = [[ext_center_x - 7 * 2.54 / 2 - 1, board_y1, battery_z + bare_ext_z[0] - 0.5],
            [ext_center_x + 7 * 2.54 / 2 + 1, board_y1 + ext_holder + ext_connector_length, battery_z + bare_ext_z[1] + 0.5]];
grove_block = [[board_x0 - grove_overhang, board_y1 - bare_grove_y - 4, battery_z], [board_x0, board_y1 + 1, board_bottom_z]];

// --- The screen: pins on the handle side, above the Cardputer ----------------------
screen_pins_y = cardputer_max[1] + 9;
screen_board_min = [-screen_board[0] / 2, screen_pins_y - screen_board[1], face_underside - screen_thickness];
screen_board_max = [screen_board[0] / 2, screen_pins_y, face_underside];
image_min = [screen_board_min[0] + image_offset_left, screen_pins_y - image_offset_pins - screen_image[1]];
image_max = image_min + screen_image;
window_min = image_min - [window_margin, window_margin];
window_max = image_max + [window_margin, window_margin];
pegs = [for (sx = [-1, 1]) for (y = [screen_board_min[1] + 2, screen_pins_y - 2])
          [sx * screen_hole_spacing[0] / 2, y]];
// EXT port: 7 columns at 2.54 pitch and 2 rows of connectors.
ext_columns_x = [for (i = [0 : 6]) ext_center_x + (i - 3) * 2.54];
ext_rows_z = [for (k = [0, 1]) battery_z + bare_ext_z[0] + 1.5 + k * 2.54];
screen_header_length = 10 * 2.54;                // 10 pins at 2.54 pitch, centered
screen_wire_zone = [[-screen_header_length / 2 - 1, screen_pins_y - 7, screen_board_min[2] - screen_wires],
                   [screen_header_length / 2 + 1, screen_pins_y, screen_board_min[2]]];

// --- Buttons ◀ ● ▶ on the child's side ------------------------------------------------
buttons_y = -box_depth / 2 + 29;
button_spacing = 34;
button_centers = [[-button_spacing, buttons_y], [0, buttons_y], [button_spacing, buttons_y]];
button_counterbore_d = 31;

// --- Volume, on the left -------------------------------------------------------------
pot_center = [-42, 8];
sleeve_clearance = 0.6;                         // clearance around the potentiometer body
pot_sleeve = pot_body + sleeve_clearance + 2 * 2;   // square sleeve around the body: it keeps it from turning
wire_guides = [[-45, 30], [-47, -12]];      // wire guides under the face, outside the clip zone
// Nut in a round recess on top of the face, just its size and hidden under the knob:
// it is screwed with a fingertip while the square sleeve holds the pot body;
// thread locker keeps it tight. The knob itself has no recess for the nut.
nut_recess_d = pot_nut_flats / cos(30) + nut_clearance;
nut_recess_depth = pot_nut_thickness + 0.1;         // the nut sits flush
nut_seat_z = box_height - nut_recess_depth; // floor of the recess, where the nut bears
pot_boss_bottom = nut_seat_z - 2;           // 2 mm of face under the nut: the pot body bears against it
pot_boss_side = nut_recess_d + 3;      // square boss under the face, which holds the recess

// --- Pillars and bottom ----------------------------------------------------------------
pillars = [[-49, -52], [49, -52], [-48, 52], [50, 52]];
pillar_d = 9;
bottom_boss = 5;                          // bottom thickness at the screws
under_screw_head = bottom_boss - screw_head_h;     // material under the screw head
pillar_relief = 12;                    // free hole above the insert
feet = [[-44, -40], [44, -40], [-44, 40], [44, 20]];   // the rear right one leaves room for the slider
foot_d = 10.5;

// --- Ports in the right wall ([Y, Z]) ----------------------------------------------------
usbc_center = [board_y1 - bare_usbc[0], battery_z + bare_usbc[1]];
usbc_opening = [13, 8];
jack_center = [board_y1 - bare_jack[0], battery_z + bare_jack[1]];
jack_opening_d = 9;
// speaker grille (in the Stamp module): next to the USB-C, child side
grille_max = [usbc_center[0] - usbc_opening[0] / 2 - 1.5, usbc_center[1] + 3.5];
grille_min = [grille_max[0] - 8, usbc_center[1] - 3.5];
// Baffles behind the openings: through an opening you see the port, not the inside.
usbc_baffle_x = cardputer_max[0] - 4.3;      // body baffle above the Stamp module, set back from the edge
usbc_baffle_y = [grille_min[0] - 3, usbc_center[0] + usbc_opening[0] / 2 + 3];   // behind the grille too
jack_baffle_x = cardputer_max[0] - 15;       // bottom wall under the board, behind the headphone jack
jack_baffle_y = [jack_center[0] - jack_opening_d / 2 - 4.5, jack_center[0] + jack_opening_d / 2 + 4.5];   // wide enough for slanted views

// --- Switch and slider -------------------------------------------------------
// The switch knob, from measurements on the assembled box (measurements.scad): middle
// of its travel, off to the left, on to the right.
bottom_clearance = 0.2;                                                // clearance all around, between the bottom and the walls
bottom_right_edge = inner_max[0] - bottom_clearance;                 // where measurement A starts
switch_knob_top = switch_measure_knob_top;                       // top of the knob, measured
switch_knob_bottom = switch_knob_top - switch_knob_height;                    // underside of the knob
switch_point = [bottom_right_edge - switch_measure_a + switch_on_direction * switch_travel / 2 + slider_offset_x,
                      board_y1 - bare_switch[1] - switch_knob_length / 2, switch_knob_bottom + switch_knob_height / 2];
// the knob sticks out of the switch case between its root and its tip (along Y)
switch_knob_root_y = board_y1 - bare_switch[1] - switch_knob_length;
switch_knob_tip_y = board_y1 - bare_switch[1];

// Slider: printed INSIDE the bottom, captive. A stem slides in a slot; above, a
// V tongue rests in a V groove; below, the tab, wider than the slot, keeps it from
// coming up. All these faces are at 45°: nothing to support. It cannot fall out either way. So the board
// slides in under its arm, slightly tilted (see board_insertion).
// The heights are those of the PRINT: the tab touches the build plate. Once freed, the slider moves down
// or up by vertical_clearance.
body_stop_center = [35.39, 44.7];        // the body stop, above the slider. Printed bodies depend on it: do not move it
guide_center = [35.7, 44.7];         // right of the EXT connectors, clear of the board
vertical_clearance = 0.3;                      // between two 45° faces, measured vertically
fork_clearance = 0.4;                       // the cap is wider than the switch knob by this clearance
travel_margin = 0.7;                      // extra travel: the slider can tilt a little, the switch must still reach the end
slider_travel = switch_travel + fork_clearance + travel_margin;
stem = [11.5, 4.4];
slot_size = [stem[0] + slider_travel, stem[1] + 2 * slide_clearance];   // the slot in the bottom, X and Y
guide_top = 13;                     // top of the guide block
groove_depth = 1.5;                       // depth of the V groove, on top of the guide
guide_wall = [2, 3];
guide_half = slot_size / 2 + guide_wall;
guide_min = guide_center - guide_half;
guide_max = guide_center + guide_half;
slot_min = guide_center - slot_size / 2;
slot_max = guide_center + slot_size / 2;
// The tab, under the bottom: centered in a recess with 45° sides, grooved so the finger grips.
plinth_top = 5.5;
tab_recess_depth = plinth_top - 1;        // depth of the recess
tab_recess_min = slot_min - [tab_recess_depth, tab_recess_depth];   // its opening, under the bottom
tab_recess_max = slot_max + [tab_recess_depth, tab_recess_depth];
recess_radius = 6;                         // its corners
tab_half = [7, 5];                    // half length and half width of the tab
tab_radius = 4.5;
tab_straight = slot_size[1] / 2 + tab_recess_depth - vertical_clearance - tab_half[1];            // height of its straight side
tab_top = slot_size[1] / 2 + tab_recess_depth - vertical_clearance - stem[1] / 2;                // where it meets the stem
tab_groove = [1.6, 4.4];               // width and spacing of the two grooves: between them, strips wide enough to hold on the build plate
plinth_wall = 1.8;                       // material around the recess, above the plate
plinth_half = slot_size / 2 + [1, 1] * (tab_recess_depth - bottom_thickness + plinth_wall);
plinth_min = [max(guide_center[0] - plinth_half[0], ext_block[1][0] + 0.1), guide_center[1] - plinth_half[1]];   // the EXT connectors pass beside it
plinth_max = guide_center + plinth_half;
// The tongue and the arm.
body_stop_z = 22;                        // underside of the body stop
slider_stop = [12, 6];                // its section
slider_top = 21.7;                    // pushed all the way up, the slider stays under the body stop
slider_tongue = [15, 8];                 // the tongue, above the guide
tongue_bottom = guide_top - groove_depth + vertical_clearance - slide_clearance;   // where the stem flares into the tongue
slider_arm_bottom = 15.8;               // underside of the arm in front of the board, above the EXT connectors
slider_arm_y = [guide_center[1] - slider_tongue[1] / 2, guide_center[1] + 2];
// The cap holds the switch knob on the left, right, front and top. The back stays open: the knob goes
// in when the board is pushed toward the handle.
fork_gap = switch_knob_width + fork_clearance;
cap_wall = 1.2;
cap_chamfer = 0.2;           // lead-in chamfer on the inner bottom edge of the walls
cap_ceiling = 17.8;                   // cap ceiling: deep, the knob does not touch it
cap_wall_bottom = 13.5;                // height validated on a test print
cap_wall_y = [switch_knob_root_y + 0.6, switch_knob_tip_y + 0.5];          // 0.6 mm from the switch case, 0.5 mm past the tip of the knob
cap_front_wall = 1.1;                    // cap wall in front of the knob, before the board edge

// --- The board support -----------------------------------------------------------------------------
// The original case holds the board by its edges, over 1.5 mm: nothing is soldered there. Same here,
// along the whole bottom edge and part of the sides. A lip holds the board when cables are pushed in.
board_support_clearance = 0.5;                   // between the bottom edge of the board and the lip
board_support_lip = 1.6;                 // lip thickness
board_support_sides = [1.4, 22];           // on the sides: width under the board, length from the bottom

// Fitting the board with the EXT connectors plugged in: [set back, height, angle] from its final place. It moves in
// tilted, rear raised, front under the slider arm, then the rear folds down onto the support.
board_insertion_pivot = [36, 12.9];        // the switch knob (Y, Z)
board_insertion = [[0, 0, 0], [0.2, -0.1, 3], [0.2, -0.2, 7], [-0.5, -0.2, 8], [-2, -0.2, 10], [-4, -0.2, 10.5], [-15, 2.2, 11.5], [-15.75, 2.8, 13],
                 [-18.25, 4.2, 16], [-20.25, 6.2, 20], [-20.25, 19.6, 20]];
connector_relief = 1;                       // the bottom is hollowed by this much under the EXT connectors: their nose dips into it when the board tilts

// --- The drawing area; for Rugby, the pitch to scale along its length: 1 mm = 1 m -----------------
// Origin at the center of the face; the handle (the posts) is behind the top try line.
pitch_try_line = 50;                      // try lines 50 m from the middle
pitch_dead_ball = 59;                // dead ball lines (9 m in-goal)
touchline_x = 52.5;                   // touchlines (70 m, stretched to fill the face)
pitch_x_scale = touchline_x / 35;         // mm per meter across the width
// --- The name: free band between the screen (and the volume knob) and the buttons --------------
name_band_min = buttons_y + button_rim_d / 2 + 1.5;
name_band_max = min(window_min[1] - 2.5, pot_center[1] - 21 / 2 - 1);
name_band_y = (name_band_min + name_band_max) / 2;
name_band_width = 2 * touchline_x - 4;     // the name stays between the touchlines

// --- The handle: goal posts made of round tubes, separate part, at mid-height ------------------
// Its two legs go through the wall into two body blocks, where an M3 screw holds them.
handle_z = box_height / 2;
handle_tube = 12;                       // diameter of the posts and the bar
handle_spacing = 71;                      // between the axes of the two posts
handle_bar_gap = 16;                    // hand opening, between the box and the bar
handle_block_y = 52;                     // the blocks run from here to the wall, behind the fork
handle_block_wall = 3;
handle_screw_y = 57;
handle_screw_seat = 6.5;                 // leg material under the screw head
handle_screw_pilot = 2.7;            // the M3 screw cuts its thread into the block
handle_screw_top = face_underside - 1;   // end of the screw hole, 4 mm below the top of the face

// --- Calculation helpers --------------------------------------------------------------------
// Gap between two rectangles [[x0, y0], [x1, y1]]; negative if they overlap.
function rect_gap(a, b) =
    let (dx = max(a[0][0] - b[1][0], b[0][0] - a[1][0]),
         dy = max(a[0][1] - b[1][1], b[0][1] - a[1][1]))
    (dx < 0 && dy < 0) ? max(dx, dy) : norm([max(dx, 0), max(dy, 0)]);
// Gap between a circle (center c, radius r) and a rectangle; negative if they touch.
function circle_rect_gap(c, r, rect) =
    let (dx = max(rect[0][0] - c[0], 0, c[0] - rect[1][0]),
         dy = max(rect[0][1] - c[1], 0, c[1] - rect[1][1]))
    norm([dx, dy]) - r;
