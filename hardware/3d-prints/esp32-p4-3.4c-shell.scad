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
//   MOUNT - a low sled with magnets underneath. Two legs rise from its side
//           rails and bolt to the cover's M4 holes (2 x M4x12). The speaker
//           sits in a bay in the sled's front block and fires forward through
//           a grille, toward whoever is at the machine. Its lead runs up a
//           covered tube from the back of the bay into the case's chin. The
//           sled is open down the middle and out the back: a trench under the
//           chin takes the USB-C plug and the paddle cable out behind the
//           machine.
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
tube_x    = 12;       // the lead tube's offset from the centre, left-right
                      //   (+ = right as you face the screen; it rises beside
                      //   the USB-C plug, inside the chin slot's +-17 mm)
tube_bore = 8.5;      // passes a PH2.0 2-pin plug (6 x 4.5 mm, 7.5 corner to corner)
tube_wall = 1.4;

/* [Rear-top mount] */
tilt      = 20;       // how far the glass leans back from vertical, degrees
                      //   (20 faces a standing person a step in front of the machine)
plug_room = 32;       // height of the case's bottom edge above the machine top:
                      //   room for the USB-C plug to drop into the trench
sled_w    = 110;      // sled width (left-right)
trench_w  = 40;       // the open channel down the middle (cables, plug, lead)
leg_w     = 14;       // legs up to the cover's M4 holes
leg_t     = 6;        // leg thickness (M4x12 screws: 6 here + 6 into the cover)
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
// Rear-top mount.
//
// World frame: z = 0 is the machine's top, -y points at the person in front of
// the machine (the sled's front face is y = 0), x is left-right. The case is
// placed by a matrix whose columns are its own axes in that frame: its +z
// (front of the glass -> back cover) points back and down by `tilt`, its +y
// (chin -> TOP mark) up and back. Its +x comes out as the world's -x, which
// only mirrors a left-right symmetric part.

sin_t = sin(tilt);
cos_t = cos(tilt);
case_r = od / 2;

bay_w  = spk_shape == "round" ? spk_d + spk_fit : spk_w + spk_fit;
bay_h  = spk_shape == "round" ? spk_d + spk_fit : spk_h + spk_fit;
grille_t = 2.0;
floor_t  = 2.0;
sled_h   = floor_t + bay_h + 2.0;          // a 2 mm roof over the bay
bay_back = 2.0;                            // wall between the bay and the trench
// the bay leaves 4 mm behind the speaker for its lead to turn into the tube
front_l  = max(grille_t + spk_depth + spk_fit + 4 + bay_back, 18);  // and room for a magnet
trench   = max(trench_w, bay_w + 4);

// Where the USB-C plug leaves the chin, in case coordinates, and where the
// case goes: that point sits `plug_room` above the machine top, 8 mm behind
// the front block (the plug angles forward as it drops into the trench).
plug_zl = lip_t + usb_from_front;
rim_z   = max(plug_room, sled_h + 4);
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

leg_z0 = shell_h;               // the cover's outside face
leg_z1 = shell_h + leg_t;
// where a leg's back face reaches the sled top: the rails run on behind that
leg_top_back = case_pt([0, (leg_z1 * sin_t - P[2] + sled_h) / cos_t, leg_z1]);
gusset_l = 22;
sled_l = leg_top_back[1] + gusset_l;

module legs() {
  for (s = [-1, 1]) place_case() difference() {
    hull() {
      translate([s * mount_spacing / 2, 0, leg_z0]) cylinder(d = leg_w, h = leg_t, $fn = 48);
      translate([s * mount_spacing / 2 - leg_w / 2, -case_r - 120, leg_z0])
        cube([leg_w, 1, leg_t]);
    }
    translate([s * mount_spacing / 2, 0, leg_z0 - 1]) cylinder(d = m4_clear, h = leg_t + 2, $fn = 32);
  }
}

module gussets() {
  // a fin behind each leg, down onto the rail; stops short of the screw head
  for (s = [-1, 1]) {
    x = s * mount_spacing / 2;
    a = case_pt([0, -leg_w, leg_z1]);          // on the leg's back, below the screw
    b = leg_top_back;                          // leg back at the sled top
    hull() {
      translate([x - 2.5, a[1] - 0.5, a[2] - 0.5]) cube([5, 1, 1]);
      translate([x - 2.5, b[1] - 0.5, b[2] - 1]) cube([5, 1, 1]);
      translate([x - 2.5, sled_l - 1, sled_h - 1]) cube([5, 1, 1]);
    }
  }
}

module speaker_bay() {
  // open underneath: the speaker pushes up into it from below (the lead
  // tube closes the back), face against the grille wall, and the machine's
  // top closes it once the mount is down
  bay_l = front_l - bay_back - grille_t;
  if (spk_shape == "round") {
    translate([0, grille_t, floor_t + bay_h / 2]) rotate([-90, 0, 0])
      cylinder(d = bay_h, h = bay_l, $fn = 96);
    translate([-bay_h / 2, grille_t, -1]) cube([bay_h, bay_l, floor_t + bay_h / 2 + 1]);
  } else
    translate([-bay_w / 2, grille_t, -1]) cube([bay_w, bay_l, floor_t + bay_h + 1]);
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

// The lead tube: a straight, covered run from the bottom of the bay's back
// wall up into the chin slot, beside the USB-C plug. It starts on the bed (so
// it prints without support, about 40 deg from vertical) and stops 0.5 mm
// short of the case's outside, cut to its curve. Thread the lead's plug up
// it from the bay before the speaker goes in.
tube_od = tube_bore + 2 * tube_wall;
tube_zl = lip_t + usb_from_front - chin_h / 2 + tube_bore / 2 + 1;  // inside the chin slot
function tube_entry(depth) = case_pt([-tube_x, -case_r + depth, tube_zl]);
tube_start = [tube_x, front_l - bay_back / 2, tube_od / 2];

module tube_outer() {
  difference() {
    hull() {
      translate(tube_start) sphere(d = tube_od, $fn = 32);
      translate(tube_entry(tube_od / 2)) sphere(d = tube_od, $fn = 32);
    }
    place_case() translate([0, 0, -10]) cylinder(d = od + 1, h = shell_h + 10);
    translate([-200, -200, -10]) cube([400, 400, 10]);   // flat on the bed
  }
}

module tube_bore() {
  hull() {
    translate(tube_start - [0, bay_back + 1, 0]) sphere(d = tube_bore, $fn = 32);
    translate(tube_start) sphere(d = tube_bore, $fn = 32);
  }
  hull() {
    translate(tube_start) sphere(d = tube_bore, $fn = 32);
    translate(tube_entry(4)) sphere(d = tube_bore, $fn = 32);   // out into the slot
  }
}

module magnet_pockets() {
  rail_x = (sled_w / 2 + trench / 2) / 2;
  pts = [[ sled_w / 2 - 9, 9], [-(sled_w / 2 - 9), 9],
         [ rail_x, sled_l * 0.55], [-rail_x, sled_l * 0.55],
         [ rail_x, sled_l - 9],    [-rail_x, sled_l - 9]];
  for (p = pts) translate([p[0], p[1], -0.01])
    cylinder(d = magnet_d, h = magnet_h + 0.01, $fn = 48);
}

module sled() {
  difference() {
    // rounded-front block, rails to the back
    hull() {
      for (sx = [-1, 1]) translate([sx * (sled_w / 2 - 6), 6, 0]) cylinder(r = 6, h = sled_h, $fn = 48);
      translate([-sled_w / 2, sled_l - 1, 0]) cube([sled_w, 1, sled_h]);
    }
    // trench: open top, bottom and back
    translate([-trench / 2, front_l, -1]) cube([trench, sled_l, sled_h + 2]);
    // soften the top front edge
    translate([-sled_w / 2 - 1, 0, sled_h]) rotate([0, 90, 0])
      linear_extrude(sled_w + 2) polygon([[0, -1], [1.5, -1], [0, 1.5]]);
  }
}

module mount() {
  difference() {
    union() {
      sled();
      tube_outer();
      intersection() {
        union() { legs(); gussets(); }
        // cut the legs off at the machine top
        translate([-200, -200, 0]) cube([400, 400, 400]);
      }
    }
    speaker_bay();
    tube_bore();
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
  color("Gainsboro", 0.4) translate([-150, -60, -2]) cube([300, sled_l + 80, 2]);
}

if (part == "shell") shell();
else if (part == "cover") cover();
else if (part == "gauge") gauge();
else if (part == "mount") mount();
else if (part == "case") case_assembly();
else assembly();
echo(str("mount: sled ", sled_w, " x ", round(sled_l), " x ", sled_h,
         " mm; case bottom ", rim_z, " mm above the machine top; top of the case ",
         round(case_pt([0, case_r, 0])[2]), " mm"));
