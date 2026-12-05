// Shell for the Waveshare ESP32-P4-WIFI6-Touch-LCD-3.4C (round, 800x800).
//
// Two printed parts plus 4 x M2.5x6 screws:
//   SHELL - a round cup. The board drops in from the back and its glass rests
//           on a thin front lip that overlaps the glass's black border (the
//           display itself is 87.6 mm across; the glass is 115 mm, so a 2.5 mm
//           lip never covers the picture or the touch area).
//   COVER - a plug that closes the back, held by 4 radial M2.5 screws through
//           the shell wall. Its flat back carries the SAME mounting interface
//           as Apollo 2's shells: 2 x M4 holes, 75 mm apart, so the
//           tondo-magnet-mount.3mf (Micra top corner) and tondo-stand.3mf
//           (counter-top) bolt straight on with 2 x M4x8.
//
// A "chin" slot at the bottom of the wall clears the USB-C plug(s) and lets
// the paddle cable out.
//
// A third part, MOUNT, stands the case on the Micra's top, toward the back of
// the machine, leaning back so the glass faces you, and houses the speaker
// that comes with the board:
//   MOUNT - one smooth pedestal with magnets underneath. The case sits in a
//           curved cradle that flows down into the base, and a back plate
//           behind the cover bolts to its M4 holes (2 x M4x12, from behind).
//           The speaker sits in a bay in the base's front and fires forward
//           through a grille, toward whoever is at the machine. Every cable
//           is hidden: a channel inside the base (open underneath, the
//           machine's top closes it) takes the USB-C plug, the paddle cable
//           and the speaker lead down from the chin and out through an
//           opening low on the back.
//
// The speaker plugs into the board's PH2.0 header through the chin. Its size
// is a MEASURE value below: set it from the speaker in your box.
//
// MEASURE BEFORE PRINTING. Waveshare publishes only the 115 mm outline; the
// numbers marked MEASURE below are best guesses. Print `part = "gauge"` first
// (a 4 mm slice, ~10 min) to check the glass fit, then set the rest.
//
// Export:  openscad -D 'part="shell"' -o shell.stl esp32-p4-3.4c-shell.scad
//          (part = "shell" | "cover" | "gauge" | "mount" | "assembly",
//           "assembly" shows the case on the mount)

part = "assembly";

/* [Board - MEASURE] */
glass_d     = 115.0;  // glass diameter (Waveshare: 115 x 115 mm outline)
body_depth  = 14.0;   // MEASURE: front of the glass to the deepest point at the back
                      //   (connectors, header pins, SD card included)
usb_angle   = 270;    // MEASURE: where the USB-C port(s) face, degrees, 270 = bottom
usb_from_front = 9.0; // MEASURE: front of the glass to the CENTRE of the USB-C port
chin_w      = 34;     // chin slot width: fits both USB-C plugs + the paddle cable
chin_h      = 9;      // chin slot height (a USB-C overmould is ~6.5 mm)

/* [Speaker - MEASURE] */
spk_shape = "box";    // "box" (a sealed rectangular cavity speaker) or "round"
spk_w     = 30.0;     // MEASURE box: width of the face that sounds (left-right)
spk_h     = 20.0;     // MEASURE box: height of that face (it stands on this edge)
spk_d     = 40.0;     // MEASURE round: frame diameter
spk_depth = 9.0;      // MEASURE: front of the speaker to its back (magnet included)
spk_fit   = 0.6;      // clearance around the speaker in its bay
lead_x    = 8;        // where the lead leaves the bay for the channel (+ = right
                      //   as you face the screen)
lead_gap  = 8.5;      // passes a PH2.0 2-pin plug (6 x 4.5 mm, 7.5 corner to corner)

/* [Rear-top mount] */
tilt      = 20;       // how far the glass leans back from vertical, degrees
                      //   (20 faces a standing person a step in front of the machine)
plug_room = 32;       // height of the case's bottom edge above the machine top:
                      //   room for the USB-C plug to drop into the hidden channel
base_w    = 121;      // pedestal width (left-right): the case's width
cradle_a  = 50;       // how far the cradle wraps up the case's sides, degrees
cradle_wall = 4;      // its thickness around the case
plate_t   = 6;        // back plate behind the cover (M4x12: 6 here + 6 into the cover)
m4_clear  = 4.5;
magnet_d  = 10.3;     // 10 x 3 mm neodymium discs, same as the magnet mount
magnet_h  = 3.2;

/* [Fit] */
fit   = 0.5;   // diametral clearance around the glass (0.25 mm a side)
wall  = 3.0;   // shell wall
lip   = 2.5;   // how far the front lip overlaps the glass edge
lip_t = 1.6;   // front lip thickness
plug_t = 7.0;  // cover thickness (depth it sits inside the shell)
plug_fit = 0.3;  // diametral clearance cover-in-shell
back_pocket = 3.0; // cover recess for the board's backside parts (0 = flat)

/* [Mounting - same as Apollo 2's shells] */
mount_spacing = 75;   // tondo-magnet-mount / -stand hole spacing
m4_pilot   = 3.7;     // printed pilot for an M4 screw threading into plastic
m4_depth   = 6.5;
m25_clear  = 2.9;     // M2.5 clearance in the shell wall
m25_pilot  = 2.3;     // M2.5 pilot in the cover rim (self-threading)

$fn = 160;

bore    = glass_d + fit;
od      = bore + 2 * wall;
shell_h = lip_t + body_depth + plug_t;   // cover sits flush with the back edge
plug_d  = bore - plug_fit;
screw_z = shell_h - plug_t / 2;          // radial screws through the cover rim
screw_angles = [45, 135, 225, 315];      // clear of the chin at 270

module shell() {
  difference() {
    cylinder(d = od, h = shell_h);
    // glass + body bore, from the lip back
    translate([0, 0, lip_t]) cylinder(d = bore, h = shell_h);
    // window through the lip
    translate([0, 0, -1]) cylinder(d = glass_d - 2 * lip, h = lip_t + 2);
    // soften the front edge
    translate([0, 0, -0.01]) difference() {
      cylinder(d = od + 2, h = 1.2);
      cylinder(d1 = od - 2.4, d2 = od + 0.01, h = 1.21);
    }
    // chin: USB-C + cable exit, open to the back edge so the board (cables
    // already plugged in) slides in from behind
    rotate([0, 0, usb_angle])
      translate([od / 2 - wall - 1, -chin_w / 2, lip_t + usb_from_front - chin_h / 2])
        cube([wall + 2, chin_w, shell_h]);
    // radial cover screws
    for (a = screw_angles)
      rotate([0, 0, a]) translate([0, 0, screw_z]) rotate([0, 90, 0])
        cylinder(d = m25_clear, h = od);
    // countersink-ish head seats so the screw heads sit flush-ish
    for (a = screw_angles)
      rotate([0, 0, a]) translate([od / 2 - 0.8, 0, screw_z]) rotate([0, 90, 0])
        cylinder(d = 5.2, h = 2);
  }
}

// The cover in its INSTALLED orientation: z = 0 is the inside face (against
// the board), z = plug_t the outside face that bolts to the mount. "cover"
// export flips it outside-face-down for printing (a real rotation, so the
// TOP mark and the chin keep their places).
module cover_installed() {
  difference() {
    cylinder(d = plug_d, h = plug_t);
    // pocket for the board's backside parts (inside face)
    if (back_pocket > 0)
      translate([0, 0, -1]) cylinder(d = plug_d - 2 * 6, h = back_pocket + 1);
    // the chin continues through the cover rim
    rotate([0, 0, usb_angle])
      translate([plug_d / 2 - 8, -chin_w / 2, -1]) cube([10, chin_w, plug_t + 2]);
    // radial M2.5 pilots (the shell-wall screws bite here), in the solid rim
    for (a = screw_angles)
      rotate([0, 0, a]) translate([plug_d / 2 - 9, 0, screw_z - (shell_h - plug_t)])
        rotate([0, 90, 0]) cylinder(d = m25_pilot, h = 10);
    // vents: a ring of slots so the P4 doesn't cook in a closed cup
    for (i = [0 : 11])
      rotate([0, 0, i * 30 + 15])
        translate([22, -1.2, -1]) cube([14, 2.4, plug_t + 2]);
    // "TOP" mark opposite the chin, debossed on the outside face
    rotate([0, 0, usb_angle + 180]) translate([44, 0, plug_t - 0.6])
      rotate([0, 0, -90]) linear_extrude(1)
        text("TOP", size = 5, halign = "center", valign = "center");
  }
  // M4 mounting bosses, 75 mm apart, horizontal (perpendicular to the chin)
  for (s = [-1, 1])
    rotate([0, 0, usb_angle + 90]) translate([s * mount_spacing / 2, 0, 0])
      difference() {
        cylinder(d = 10, h = plug_t);
        translate([0, 0, plug_t - m4_depth]) cylinder(d = m4_pilot, h = m4_depth + 0.01);
        translate([0, 0, plug_t - 0.6]) cylinder(d1 = m4_pilot, d2 = m4_pilot + 1.2, h = 0.61);
      }
}

module cover() {  // print orientation: outside (mounting) face down
  rotate([0, 180, 0]) translate([0, 0, -plug_t]) cover_installed();
}

// A 4 mm slice of the shell's front (lip + first few mm of bore): print it,
// press the glass in from the back, and adjust `fit` before the full print.
module gauge() {
  intersection() {
    shell();
    cylinder(d = od + 1, h = lip_t + 2.5);
  }
}

// ---------------------------------------------------------------------------
// Rear-top mount: one smooth pedestal.
//
// World frame: z = 0 is the machine's top, -y points at the person in front of
// the machine (the pedestal's front face is y = 0), x is left-right. The case
// is placed by a matrix whose columns are its own axes in that frame: its +z
// (front of the glass -> back cover) points back and down by `tilt`, its +y
// (chin -> TOP mark) up and back. Its +x comes out as the world's -x, which
// only mirrors a left-right symmetric part.
//
// The body is the convex hull of a rounded base, two "horns" that wrap the
// case's sides and a back plate behind the cover; the case's own cylinder is
// then cut out of it, so the case sits in a curved cradle that flows down
// into the base. Everything else is hidden inside: a channel under the case
// (open underneath, the machine's top closes it) takes the USB-C plug, the
// paddle cable and the speaker lead down from the chin and out through an
// opening low on the back.

sin_t = sin(tilt);
cos_t = cos(tilt);
case_r = od / 2;

bay_w  = spk_shape == "round" ? spk_d + spk_fit : spk_w + spk_fit;
bay_h  = spk_shape == "round" ? spk_d + spk_fit : spk_h + spk_fit;
grille_t = 2.0;
floor_t  = 2.0;
base_h   = floor_t + bay_h + 2.0;           // the base's straight front face
bay_back = 2.0;                             // wall between the bay and the channel
// the bay leaves 4 mm behind the speaker for its lead to turn
front_l  = max(grille_t + spk_depth + spk_fit + 4 + bay_back, 16);
chan_w   = max(chin_w + 4, bay_w + 4);      // the hidden cable channel
chan_h   = base_h - 4;

// Where the USB-C plug leaves the chin, in case coordinates, and where the
// case goes: that point sits `plug_room` above the machine top, 8 mm behind
// the speaker bay (the plug angles forward as it drops into the channel).
plug_zl = lip_t + usb_from_front;
rim_z   = max(plug_room, base_h + 4);
rim_y   = front_l + 8 + rim_z * sin_t / cos_t;
P = [0,
     rim_y + case_r * sin_t - plug_zl * cos_t,
     rim_z + case_r * cos_t + plug_zl * sin_t];

module place_case() {
  multmatrix([[-1, 0,      0,      P[0]],
              [ 0, sin_t,  cos_t,  P[1]],
              [ 0, cos_t, -sin_t,  P[2]],
              [ 0, 0,      0,      1  ]]) children();
}

// world position of a point given in case coordinates
function case_pt(p) = [-p[0] + P[0],
                       p[1] * sin_t + p[2] * cos_t + P[1],
                       p[1] * cos_t - p[2] * sin_t + P[2]];

back_z = shell_h + plate_t;                 // the back plate's back face, case coords
// the base runs back far enough to sit well behind the display's weight
base_d = case_pt([0, 0, shell_h / 2])[1] + 24;
base_r = 10;                                // corner radius, seen from above
edge_r = 3;                                 // rounding of the base's top edge

module rounded_corner(x, y, z) {            // a torus: plan radius base_r, edge edge_r
  translate([x, y, z]) rotate_extrude($fn = 48)
    translate([base_r - edge_r, 0]) circle(r = edge_r, $fn = 24);
}

module body() {
  hull() {
    // base: flat bottom, rounded corners and top edge
    for (sx = [-1, 1], y = [base_r, base_d - base_r]) {
      translate([sx * (base_w / 2 - base_r), y, 0]) cylinder(r = base_r, h = 0.01, $fn = 48);
      rounded_corner(sx * (base_w / 2 - base_r), y, base_h - edge_r);
    }
    // horns up the case's sides, from the glass's plane to the back plate
    for (a = [270 - cradle_a, 270 + cradle_a], zl = [edge_r, back_z - edge_r])
      place_case() rotate([0, 0, a]) translate([case_r + cradle_wall - edge_r, 0, zl])
        sphere(r = edge_r, $fn = 24);
    // back plate behind the cover, up past the M4 holes (their counterbores
    // stay inside it)
    for (sx = [-1, 1], zl = [shell_h + edge_r, back_z - edge_r])
      place_case() translate([sx * (mount_spacing / 2 + 10 - edge_r), 16 - edge_r, zl])
        sphere(r = edge_r, $fn = 24);
  }
}

module case_envelope() {
  // the case's outside, run forward out of the body so nothing covers the glass
  place_case() translate([0, 0, -100]) cylinder(d = od + 0.6, h = shell_h + 100);
}

module cable_channel() {
  // under the case, open underneath and out of the back; round-topped
  hull() for (sx = [-1, 1]) {
    translate([sx * (chan_w / 2 - 6), front_l, chan_h - 6]) rotate([-90, 0, 0])
      cylinder(r = 6, h = base_d + 50, $fn = 32);
    translate([sx * (chan_w / 2 - 6) - 6, front_l, -1]) cube([12, base_d + 50, 1]);
  }
  // the chimney: from the case's chin slot straight down into it
  place_case()
    translate([-chin_w / 2, -case_r - 60, lip_t + usb_from_front - chin_h / 2])
      cube([chin_w, 60 + wall + 2, shell_h - (lip_t + usb_from_front - chin_h / 2)]);
}

module speaker_bay() {
  // open underneath: the speaker pushes up into it from below, face against
  // the grille wall, and the machine's top closes it once the mount is down
  bay_l = front_l - bay_back - grille_t;
  if (spk_shape == "round") {
    translate([0, grille_t, floor_t + bay_h / 2]) rotate([-90, 0, 0])
      cylinder(d = bay_h, h = bay_l, $fn = 96);
    translate([-bay_h / 2, grille_t, -1]) cube([bay_h, bay_l, floor_t + bay_h / 2 + 1]);
  } else
    translate([-bay_w / 2, grille_t, -1]) cube([bay_w, bay_l, floor_t + bay_h + 1]);
  // a notch at the bottom of the bay's back wall lets the lead (and its
  // plug) through into the channel
  translate([lead_x - lead_gap / 2, front_l - bay_back - 1, -1])
    cube([lead_gap, bay_back + 2, lead_gap + 1]);
  // grille: horizontal slots across the speaker's face
  face_w = bay_w - 4;
  face_h = bay_h - 4;
  n = max(1, floor((face_h + 1.6) / 3.2));
  for (i = [0 : n - 1]) {
    z = floor_t + 2 + (face_h - (n - 1) * 3.2) / 2 + i * 3.2;
    half = spk_shape == "round"
      ? sqrt(max(0, pow(face_h / 2, 2) - pow(z - floor_t - bay_h / 2, 2)))
      : face_w / 2;
    if (half > 2)
      hull() for (sx = [-1, 1])
        translate([sx * (half - 0.8), -1, z]) rotate([-90, 0, 0])
          cylinder(d = 1.6, h = grille_t + 2, $fn = 16);
  }
}

module crush_ribs() {
  // two soft ribs that pinch the speaker so it doesn't buzz or drop out; add
  // a dab of hot glue if yours is loose
  if (spk_shape == "box")
    for (s = [-1, 1])
      translate([s * (bay_w / 2) - 0.4, grille_t + 2, floor_t + 2])
        cube([0.8, spk_depth - 3, bay_h - 4]);
}

module screw_holes() {
  // M4 through the back plate into the cover; the heads sit in counterbores
  for (sx = [-1, 1]) place_case() translate([sx * mount_spacing / 2, 0, 0]) {
    translate([0, 0, shell_h - 1]) cylinder(d = m4_clear, h = plate_t + 2, $fn = 32);
    translate([0, 0, shell_h + plate_t]) cylinder(d = 8.5, h = 80, $fn = 40);
  }
}

module magnet_pockets() {
  mx = base_w / 2 - 13;
  for (sx = [-1, 1], y = [13, base_d / 2, base_d - 13])
    translate([sx * mx, y, -0.01]) cylinder(d = magnet_d, h = magnet_h + 0.01, $fn = 48);
}

module mount() {
  difference() {
    body();
    case_envelope();
    cable_channel();
    speaker_bay();
    screw_holes();
    magnet_pockets();
  }
  crush_ribs();
}

// a stand-in for the speaker, for the assembly view
module speaker_dummy() {
  if (spk_shape == "round")
    translate([0, grille_t + 0.3, floor_t + bay_h / 2]) rotate([-90, 0, 0])
      cylinder(d = spk_d, h = spk_depth, $fn = 64);
  else
    translate([-spk_w / 2, grille_t + 0.3, floor_t + spk_fit / 2]) cube([spk_w, spk_depth, spk_h]);
}

module case_assembly() {
  color("DimGray") shell();
  color("Silver", 0.9) translate([0, 0, shell_h - plug_t]) cover_installed();
}

module assembly() {
  place_case() case_assembly();
  place_case() color("Black") translate([0, 0, lip_t]) cylinder(d = glass_d, h = 1.5);  // the glass
  color("SteelBlue") mount();
  color("Black") speaker_dummy();
  // the machine's top, for reference
  color("Gainsboro", 0.4) translate([-150, -60, -2]) cube([300, base_d + 80, 2]);
}

if (part == "shell") shell();
else if (part == "cover") cover();
else if (part == "gauge") gauge();
else if (part == "mount") mount();
else if (part == "case") case_assembly();
else assembly();
echo(str("mount: base ", base_w, " x ", round(base_d), " mm; case bottom ", rim_z,
         " mm above the machine top; top of the case ",
         round(case_pt([0, case_r, 0])[2]), " mm"));
