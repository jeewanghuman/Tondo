// "Gauge": a case and stand for the Waveshare ESP32-P4-WIFI6-Touch-LCD-3.4C
// (round, 800x800), for the top of a La Marzocco Micra, toward the back.
//
// The round display is dressed as an espresso machine's pressure gauge: a
// fluted bezel, a deep can (diamond-knurled, like the base's rim) with a domed back, a fitting underneath, and a
// curved stem rising from a flanged base that sits on the machine's top. The
// base doubles as the speaker's housing -- a small 28 x 31 x 15 mm cavity
// speaker with two screw ears lies face-up inside it and plays up through a
// pattern of holes laid out like a group head's shower screen -- and the
// stem is the conduit: the USB-C cable, the paddle cable and the speaker's
// wire all run up inside it, so none of them shows.
//
// Four printed parts, 2 x M3x16 countersunk screws, 2 x M2 self-tapping
// screws (~6 mm) for the speaker, 6 x 10x3 mm magnets:
//   SHELL - the gauge's front: bezel and can. The board drops in from the
//           back (cables already plugged in, through the slot in the
//           fitting) and its glass rests on a thin lip over the glass's black
//           border (the picture is 87.6 mm across, the glass 115 mm).
//           Print it BACK-EDGE-DOWN (the exported file is turned that way),
//           so the bezel's face is the print's last, smooth top surface and
//           the plate's texture lands on the hidden back edge. The glass lip
//           is the one overhang: let the slicer support it from the plate
//           (tree supports, "on build plate only"); their marks are hidden
//           behind the glass's black border.
//   COVER - the domed back: a plug with three lugs that twist-lock into
//           grooves inside the can (a 30-degree turn, clockwise from behind,
//           like a jar lid -- no screws), with vents round the crown and the
//           idle screen's lion (or the name) in its middle.
//           Print it dome-up.
//   SPRINGS - a small loose ring with three 45-degree spring arms that sits
//           between the cover and the board's back plate and holds the glass
//           against the lip once the cover locks. Print it flat.
//   STEM  - base, stem and the fitting's collar in one piece. Two bosses on
//           the collar drop into sockets in the flat under the can, which
//           locates the head; two countersunk M3s come DOWN through them from
//           inside the can (before the board goes in), so no screw shows; the
//           collar's funnel takes the cables from anywhere along the slot
//           down into the stem. The speaker pushes up into a pocket in the
//           base until its ears meet a roof (they sit halfway down it), and two
//           M2 self-tappers go up through them; the machine's top closes the
//           pocket, and the channels underneath.
//           Print it standing up.
//
// MEASURED (owner, 2026-12): the glass fit (the fit slice prints well at
// `fit` = 0.5) and the board's depth (30 mm, connectors included). The
// speaker is from its seller's drawing: 28 x 31 x 15 mm, 43 mm across the
// ears, 160 mm of wire. Print `part = "fit"` first (a 4 mm slice,
// ~10 min) if you change the glass fit.
//
// Export:  tools/case_3mf.py (all the .3mf files), or one part:
//          openscad -D 'part="shell"' -o shell.stl esp32-p4-3.4c-shell.scad
//          (part = "shell" | "cover" | "springs" | "stem" | "fit" | "assembly")
//
// MULTI-COLOUR (an AMS): three parts also export as pieces that share their
// faces, each split on one print layer so a second colour costs one swap --
// "shell_bezel" + "shell_can", "cover" + "cover_name" (an inlay flush in the
// name's deboss), "stem_base" + "stem_column". tools/case_3mf.py writes one
// -multicolor.3mf per part, its pieces as coloured objects that Bambu Studio
// merges into one object already on filaments 1 white / 2 silver / 3 black
// (its rationale is in that script). "colours" renders the assembly in the
// suggested ones (c_bezel / c_body / c_column / c_name below).
//
// Previews and renders need nothing but OpenSCAD; the screen's holes are 2D
// unions, so a full render of the stem takes under a minute.

part = "assembly";

/* [Board] */
glass_d     = 115.0;  // glass diameter (Waveshare: 115 x 115 mm outline)
body_depth  = 30.0;   // front of the glass to the deepest point at the back
                      //   (connectors included; measured 30)
back_room   = 1.0;    // room behind the tallest connector (body_depth includes it)
board_back  = 15.0;   // front of the glass to the flat plate on the board's back
                      //   (measured 15), where the springs press

/* [Speaker] */
spk_shape = "box";    // "box" (a rectangular speaker) or "round"
spk_w     = 28.0;     // box: left-right, across the ears' direction (drawing: 28)
spk_h     = 31.0;     // box: front-back -- it lies face-up, its wire toward the stem (31)
spk_d     = 40.0;     // round: frame diameter
spk_depth = 15.0;     // its height as it lies (drawing: 15)
spk_ear_l = 43.0;     // tip to tip across the two screw ears (0 = no ears)
spk_ear_w = 11.0;     // the ears' width, front-back (centred on the box)
spk_ear_z = 7.5;      // the speaker's face to the middle of its ears (owner: halfway down)
spk_ear_t = 1.2;      // the ears' thickness
spk_ear_ztol = 2;     // the ears may sit anywhere in this window round spk_ear_z
                      // (+-1): the base is this much taller, and the speaker
                      // hangs from its ears with its face just under the screen
spk_screw_sp = 36;    // between the ears' screw holes, centre to centre (estimated:
                      // each hole in the middle of its 7.5 mm ear -- measure yours)
spk_screw_tol = 2;    // ...give or take this much: each pilot is a slot along the ear
spk_pilot = 1.6;      // pilot for an M2 self-tapping screw (0 = no screws); its
                      // thread bites the slot's two sides
spk_fit   = 0.6;

/* [Look] */
tilt      = 20;       // the gauge leans back this far, degrees, to face you
head_h    = 58;       // height of the fitting's flat (under the can) above the machine
bezel_rise = 3.25;    // how far the bezel stands proud of the can, radially
bezel_l   = 9;        // bezel depth, front to back (its back 45-degree taper included)
flutes    = 96;       // grooves round the bezel
knurl_d   = 0.9;      // the diamond knurl round the can and the base's rim: depth
                      // (0 = plain); its diamonds line up with the bezel's flutes
dome_h    = 6;        // how far the back domes out behind the can (solid: keep it low)
name      = "TONDO";  // on the dome's crown ("" for none)
logo      = "../../tools/logo/la-marzocco-lion.svg";
                      // ...shown INSTEAD of the name when set: an SVG of filled
                      //   shapes (here the idle screen's lion), relative to this
                      //   file; "" = the name
logo_size = [0, 36];  // the logo's [width, height] on the crown, mm (0 = follows
                      //   the other); keep it inside the ring, 44 mm across
base_d    = 116;      // the flanged base, centred on the stem (the head leans back
                      //   over it: keep the gauge's weight inside it)
stem_od   = 28;
stem_bore = 17;       // passes a USB-C plug (12.4 x 6.5 overmould, ~14 corner to corner)
stem_r    = 40;       // radius of the stem's bend

/* [Fit] */
fit   = 0.5;   // diametral clearance around the glass (0.25 mm a side)
wall  = 3.0;   // can wall
lip   = 2.5;   // how far the front lip overlaps the glass edge
lip_t = 1.6;   // front lip thickness
plug_t = 5.5;  // the cover's plug (the depth it sits inside the can; its lugs lock behind
               //   a 2 mm lip at the can's back edge)
plug_fit = 0.3;
chin_w = 20;   // the slot down into the stem: the USB-C plug + the other wires
funnel_l = 14; // the slot reaches this far ahead of the stem's axis (and back to the
               //   can's back edge); the collar's funnel matches it
lug_t     = 2.0;  // the cover's twist-lock: three lugs this thick (front-back)...
lug_r     = 1.2;  //   ...standing this proud of the plug...
lug_w     = 16;   //   ...this many degrees wide
lug_twist = 30;   // degrees from where the lugs drop in to where they lock
lug_squeeze = 0.1; // how hard the last few degrees pull the cover home (sand the
                  //   grooves' back faces if it won't turn; raise it if it's loose)
m3_clear  = 3.4;
m3_pilot  = 2.5;
key_d     = 7.0;  // locating key: a boss round each collar screw...
key_h     = 1.2;  //   ...standing this proud of the collar
key_fit   = 0.4;  //   diametral clearance in its socket in the fitting
magnet_d  = 10.3;
magnet_h  = 3.2;

/* [Springs] */
spring_preload = 1.5; // how far the cover squashes each spring when it locks
spring_t  = 1.4;      // arm thickness: ~2 N per arm at 1.5 mm (stiffness goes as t^3)
spring_w  = 6;        // arm width, and the pad's diameter
spring_r  = 11;       // the arms run round this circle; pads within ~14 mm of the
                      //   centre, on the board's flat plate whichever way it turns
                      //   (the USB-A port and the 40-pin header start ~16 mm out)
hub_t     = 1.6;

$fn = 160;

// the speaker lies on the machine's top, under the base's shower screen,
// as far forward as the base's wall allows (clear of the flare round the stem)
spk_x    = spk_shape == "round" ? spk_d + spk_fit : spk_w + spk_fit;
spk_y    = spk_shape == "round" ? spk_d + spk_fit : spk_h + spk_fit;
screen_t = 1.6;                            // the screen's skin over the speaker
base_h   = max(14, spk_depth + 0.5 + spk_ear_ztol + screen_t);
r_base   = base_d / 2;
spk_cy   = -(sqrt(pow(r_base - 5, 2) - pow(spk_x / 2, 2)) - spk_y / 2);
// the ears' slot stops under a roof the ears always reach first: with them
// at the far end of the window the face still clears the screen's skin
// (base_h - screen_t) by 0.25, at the near end the speaker's back stays
// 0.25 inside the base's underside
ear_roof    = base_h - screen_t - (spk_ear_z + spk_ear_ztol / 2) + spk_ear_t / 2 - 0.25;
spk_face_z  = ear_roof - spk_ear_t / 2 + spk_ear_z;   // the face, ears as drawn
assert(ear_roof - spk_ear_t / 2 + spk_ear_z - spk_ear_ztol / 2 - spk_depth >= 0,
       "the speaker would hang out of the base's underside");
spk_pilot_l = base_h - 1 - 1.2 - ear_roof;  // stops 1.2 under the screen's dimples
assert(spk_ear_z + spk_ear_t / 2 <= spk_depth, "the ears are below the speaker");
assert(spk_pilot == 0 || spk_pilot_l >= 4, "too little above the ears for the screws");
assert(spk_pilot == 0 || (spk_screw_sp / 2 - spk_screw_tol - spk_pilot / 2 >= spk_x / 2 + 0.5
                          && spk_screw_sp / 2 + spk_screw_tol + spk_pilot / 2 <= spk_ear_l / 2),
       "the screw slots run off the ears");
assert(spk_cy + spk_y / 2 <= -(stem_bore / 2 + 3), "the speaker doesn't fit in front of the stem; widen base_d");

bore    = glass_d + fit;
od      = bore + 2 * wall;                 // the can
r_can   = od / 2;
r_bezel = r_can + bezel_rise;
shell_h = lip_t + body_depth + back_room + plug_t;   // cover plug flush with the back edge
plug_d  = bore - plug_fit;
lug_angles = [90, 210, 330];               // clear of the slot at 270 as they twist
lug_z0  = shell_h - plug_t;                // the lugs' front face, in the can
// the fitting: a flat under the can, flush with the bezel's bottom, 44 wide
fit_w   = 44;
r_flat  = r_bezel;
fit_zc  = shell_h / 2;                     // the stem's axis, front-to-back
chin_z0 = fit_zc - funnel_l;               // where the slot starts
fit_screw_x = 17;                          // the two M3s, either side of the stem
m3_head_d = 7.2;                           // M3 countersunk head (6.72 max) + clearance
m3_csk    = (m3_head_d - m3_clear) / 2;    // its 90-degree seat's depth
// the head's top, measured up from the fitting's flat: just under the bore's
// lowest point over the head, so nothing stands proud into the board's room
m3_head_z = r_flat - sqrt(pow(bore / 2, 2) - pow(fit_screw_x - m3_head_d / 2, 2)) - 0.1;

// ---------------------------------------------------------------- knurl
//
// A diamond knurl cut into a cylinder's outside, like a machine's knob or a
// tamper's grip: two sets of 45-degree grooves, `n` round the full circle,
// leaving square-based pyramids whose tips are the cylinder's own surface.
// The pattern fades out over its outer half-diamond (top, bottom and, for a
// sector, both ends), so it blends into the plain surface with no step.
// The grooves' faces lean ~33 degrees from the wall, so a vertical wall
// prints it with no support.
//
// knurl_cut() is the solid to SUBTRACT: the band of material outside the
// knurled surface, between radius r - depth and r + 1. Keep that annulus
// clear of anything else on the part.
function knurl_r(r, depth, i, j, edge) =
  (i + j) % 2 != 0 || edge ? r + 0.05 : r - depth;    // tip : groove crossing

module knurl_solid(r, z0, z1, n, depth, a0, a1) {
  full = a1 - a0 >= 360;
  da   = 180 / n;                          // a half-diamond, in degrees
  hz   = PI * r / n;                       // ...and in mm (the grooves run at 45)
  K    = floor((z1 - z0) / hz);
  zb   = (z0 + z1) / 2 - K * hz / 2;
  i0   = full ? 0 : ceil(a0 / da);
  i1   = full ? 2 * n : floor(a1 / da);
  M    = i1 - i0;                          // columns: M (wrapping) or M + 1
  C    = full ? M : M + 1;
  ri   = r - depth - 0.5;
  // outer points, then inner, row by row
  pts = [for (o = [0, 1], j = [0 : K], c = [0 : C - 1])
           let(i = i0 + c, a = i * da,
               edge = j == 0 || j == K || (!full && (c == 0 || c == C - 1)),
               rr = o == 0 ? knurl_r(r, depth, i + 2 * n, j, edge) : ri)
           [rr * cos(a), rr * sin(a), zb + j * hz]];
  function P(c, j) = j * C + (c % C);
  function Q(c, j) = (K + 1) * C + j * C + (c % C);
  cs = M;                                  // cells across
  faces = concat(
    // outer: split each cell along the diagonal joining its groove crossings
    [for (c = [0 : cs - 1], j = [0 : K - 1], t = [0, 1])
       let(A = P(c, j), B = P(c, j + 1), Cc = P(c + 1, j + 1), D = P(c + 1, j),
           even = (i0 + c + 2 * n + j) % 2 == 0)
       even ? (t == 0 ? [A, B, Cc] : [A, Cc, D]) : (t == 0 ? [A, B, D] : [B, Cc, D])],
    // inner
    [for (c = [0 : cs - 1], j = [0 : K - 1])
       [Q(c, j), Q(c + 1, j), Q(c + 1, j + 1), Q(c, j + 1)]],
    // bottom and top
    [for (c = [0 : cs - 1]) [P(c, 0), P(c + 1, 0), Q(c + 1, 0), Q(c, 0)]],
    [for (c = [0 : cs - 1]) [P(c, K), Q(c, K), Q(c + 1, K), P(c + 1, K)]],
    // the sector's two ends
    full ? [] : [for (j = [0 : K - 1]) [P(0, j), Q(0, j), Q(0, j + 1), P(0, j + 1)]],
    full ? [] : [for (j = [0 : K - 1]) [P(C - 1, j), P(C - 1, j + 1), Q(C - 1, j + 1), Q(C - 1, j)]]);
  polyhedron(points = pts, faces = faces, convexity = 6);
}

module knurl_cut(r, z0, z1, n, depth, a0 = 0, a1 = 360) {
  if (depth > 0) {
    full = a1 - a0 >= 360;
    da = 180 / n;
    hz = PI * r / n;
    K  = floor((z1 - z0) / hz);
    zb = (z0 + z1) / 2 - K * hz / 2;
    b0 = full ? 0 : ceil(a0 / da) * da + 0.05;
    b1 = full ? 360 : floor(a1 / da) * da - 0.05;
    difference() {
      translate([0, 0, zb + 0.01]) rotate([0, 0, b0])
        rotate_extrude(angle = b1 - b0, $fn = 2 * n)
          translate([r - depth - 0.2, 0]) square([depth + 1.2, K * hz - 0.02]);
      knurl_solid(r, z0, z1, n, depth, a0, a1);
    }
  }
}

// ---------------------------------------------------------------- the head

// the can's cross-section with the fitting's flat underneath
module can_2d(r) {
  hull() {
    circle(r = r);
    translate([-fit_w / 2, -r_flat]) square([fit_w, 1]);
  }
}

module bezel_2d() {
  difference() {
    circle(r = r_bezel);
    for (i = [0 : flutes - 1]) rotate(i * 360 / flutes)
      translate([r_bezel + 0.45, 0]) circle(d = 2.1, $fn = 16);
  }
}

module shell() {
  difference() {
    union() {
      // fluted bezel, its front edge eased, its back tapering down to the can
      // at 45 degrees -- so it prints back-edge-down with no overhang
      intersection() {
        linear_extrude(bezel_l) bezel_2d();
        union() {
          cylinder(r1 = r_bezel - 1.2, r2 = r_bezel + 0.01, h = 1.2);
          translate([0, 0, 1.2]) cylinder(r = r_bezel + 1, h = bezel_l - 1.2 - bezel_rise);
          translate([0, 0, bezel_l - bezel_rise])
            cylinder(r1 = r_bezel + 0.01, r2 = r_can, h = bezel_rise);
        }
      }
      linear_extrude(shell_h) can_2d(r_can);
    }
    // glass + body bore, from the lip back
    translate([0, 0, lip_t]) cylinder(d = bore, h = shell_h);
    // window through the lip, with a small chamfer toward the glass
    translate([0, 0, -1]) cylinder(d = glass_d - 2 * lip, h = lip_t + 2);
    translate([0, 0, -0.01]) cylinder(d1 = glass_d - 2 * lip + 1.6, d2 = glass_d - 2 * lip, h = 0.8);
    // the slot down into the stem, open to the back edge so the board slides
    // in with its cables plugged
    translate([-chin_w / 2, -r_flat - 1, chin_z0]) cube([chin_w, r_flat - r_can + wall + 3, shell_h]);
    // the cover's twist-lock: no screws show
    for (a = lug_angles) bayonet_cut(a);
    // the knurl round the can: between the bezel and the twist-lock's
    // grooves (so the wall over them keeps its 1.65 mm), and round the top,
    // stopping short of where the can flares into the fitting
    knurl_cut(r_can, bezel_l + 1.5, lug_z0 - 2, flutes, knurl_d, -40, 220);
    // the stem's two M3s go DOWN from inside the can, through the fitting,
    // into the collar -- so nothing shows outside. Each passes through a
    // socket under the fitting that takes the collar's locating boss; its
    // countersunk head sits just below the bore's lowest point over it, so
    // the board slides in over it.
    for (sx = [-1, 1])
      translate([sx * fit_screw_x, -r_flat - 0.01, fit_zc]) rotate([-90, 0, 0]) {
        cylinder(d = m3_clear, h = r_flat, $fn = 24);
        cylinder(d = key_d + key_fit, h = key_h + 0.2, $fn = 48);
        translate([0, 0, m3_head_z - m3_csk]) cylinder(d1 = m3_clear, d2 = m3_head_d, h = m3_csk, $fn = 32);
        translate([0, 0, m3_head_z - 0.01]) cylinder(d = m3_head_d, h = 12, $fn = 32);
      }
  }
}

// The twist-lock in the can's wall, for the lug that locks at angle `a`
// (viewed from behind, the cover turns clockwise to lock, like a jar lid):
// a channel down from the back edge where the lug drops in, `lug_twist`
// round from its locked place, and a groove the lug turns along. The
// groove's back face (the lip that holds the cover) sits clear of the lug
// until the last few degrees, then steps down to `lug_squeeze` short of
// it, which pulls the cover's rim tight against the can.
groove_r0 = bore / 2 - 1;
groove_dr = (plug_d / 2 + lug_r + 0.3) - groove_r0;   // into the wall, 0.3 past the lug
module groove_arc(a0, a1, z0, z1) {
  rotate([0, 0, a0]) rotate_extrude(angle = a1 - a0, $fn = 360)
    translate([groove_r0, z0]) square([groove_dr, z1 - z0]);
}
module bayonet_cut(a) {
  zf = lug_z0 - 0.6;                       // generous in front: the rim is the stop
  zl = lug_z0 + lug_t;                     // the lug's back face, cover home
  ramp = 6;
  // the channel the lug drops down
  groove_arc(a + lug_twist - lug_w / 2 - 1, a + lug_twist + lug_w / 2 + 1, zf, shell_h + 1);
  // the free run: 0.5 clear behind the lug
  groove_arc(a + lug_w / 2 + ramp, a + lug_twist, zf, zl + 0.5);
  // the ramp, in 1-degree steps, down to the locked place
  for (i = [0 : ramp - 1])
    groove_arc(a + lug_w / 2 + i, a + lug_w / 2 + i + 1.01, zf,
               zl - lug_squeeze + (0.5 + lug_squeeze) * (i + 1) / ramp);
  groove_arc(a - lug_w / 2 - 1, a + lug_w / 2 + 0.01, zf, zl - lug_squeeze);
}

// The cover in its INSTALLED orientation, which is also how it prints: z = 0
// is the inside face (against the board, on the bed), the dome rises behind.
dome_flat = 0.55;                          // the crown's flat, as a fraction of the dome
module dome_solid() {
  intersection() {
    scale([1, 1, dome_h / r_can]) sphere(r = r_can, $fn = 160);
    cylinder(r = r_can + 1, h = dome_h * sqrt(1 - dome_flat * dome_flat));
  }
}

module cover_installed() {
  crown_z = plug_t + dome_h * sqrt(1 - dome_flat * dome_flat);
  difference() {
    union() {
      cylinder(d = plug_d, h = plug_t);
      translate([0, 0, plug_t]) dome_solid();
      // the twist-lock's lugs, at the plug's inner end (they print on the bed)
      for (a = lug_angles) rotate([0, 0, a - lug_w / 2])
        rotate_extrude(angle = lug_w, $fn = 360) translate([plug_d / 2 - 1, 0]) square([lug_r + 1, lug_t]);
    }
    // the slot continues through the plug's rim -- widened by the twist, so
    // the plug clears cables lying in the slot while it turns (hidden behind
    // the dome)
    hull() for (t = [0, -lug_twist]) rotate([0, 0, t])
      translate([-chin_w / 2, -plug_d / 2 - 1, -1]) cube([chin_w, 9, plug_t + 0.5]);
    // vents: a ring of radial slots round the crown
    for (i = [0 : 23]) rotate([0, 0, i * 15 + 7.5])
      hull() for (r = [27, 41]) translate([r, 0, -1]) cylinder(d = 2.6, h = crown_z + 2, $fn = 16);
    // a fine ring and the name on the crown, read from behind
    translate([0, 0, crown_z - name_d]) linear_extrude(1) name_2d();
  }
}

module cover() { cover_installed(); }

// The ring + name (or logo), as a 2D shape (debossed name_d deep into the
// crown; the multi-colour cover_name inlay fills it)
name_d = 0.6;
module name_2d() {
  difference() { circle(r = 23, $fn = 160); circle(r = 22.2, $fn = 160); }
  if (logo != "")
    intersection() {
      resize(logo_size, auto = true) import(logo, center = true);
      circle(r = 21.4, $fn = 160);           // never into the ring
    }
  else if (name != "")
    text(name, size = 6.5, halign = "center", valign = "center",
         font = "Liberation Sans:style=Bold", spacing = 1.25);
}

// ---------------------------------------------------------- multi-colour parts
//
// For an AMS: each printed part split where a second colour can start on one
// layer, so it costs one filament swap, not hundreds. The pieces share their
// faces exactly; tools/case_3mf.py writes each part's pieces as coloured
// objects in one 3MF, which Bambu Studio merges into one multi-part object.
//   shell: the bezel (its front 9 mm, lip and fitting's front included) |
//          the can -- printed back edge down, the bezel is the last 9 mm
//   cover: the body | the ring + name, an inlay flush with the crown (the
//          top 0.6 mm of a dome-up print)
//   stem:  the base | the flare, stem and collar above it
mc_big = 400;
module mc_below(z) { translate([-mc_big / 2, -mc_big / 2, -mc_big]) cube([mc_big, mc_big, mc_big + z]); }
module mc_above(z) { translate([-mc_big / 2, -mc_big / 2, z]) cube([mc_big, mc_big, mc_big]); }
module shell_bezel() { intersection() { shell(); mc_below(bezel_l); } }
module shell_can()   { intersection() { shell(); mc_above(bezel_l); } }
module cover_name()  {
  crown_z = plug_t + dome_h * sqrt(1 - dome_flat * dome_flat);
  translate([0, 0, crown_z - name_d]) linear_extrude(name_d) name_2d();
}
// (0.2 above the base's top: a cut in the plane of that face leaves
// zero-thickness slivers; the flare's first layer goes with the base)
module stem_base()   { intersection() { stem(); mc_below(base_h + 0.2); } }
module stem_column() { intersection() { stem(); mc_above(base_h + 0.2); } }

// A 4 mm slice of the shell's front: print it, press the glass in from the
// back, and adjust `fit` before the full print.
module fit_slice() {
  intersection() {
    shell();
    cylinder(r = r_bezel + 2, h = lip_t + 2.5);
  }
}

// ---------------------------------------------------------------- placement
//
// World frame: z = 0 is the machine's top, -y points at the person in front of
// the machine, x is left-right; the base is centred on the origin. The head
// is placed by a matrix whose columns are its own axes in that frame: its +z
// (glass -> back) points back and down by `tilt`, its +y (fitting -> top) up
// and back. Its +x comes out as the world's -x, which only mirrors a
// left-right symmetric part.

sin_t = sin(tilt);
cos_t = cos(tilt);
up    = [0, sin_t, cos_t];                 // the stem's direction at the top

collar_h   = 7;                            // the collar's flat part, then a taper
collar_tap = 16;                           // <= 45 deg everywhere once the stem leans 20
stem_top_l = 3;                            // straight run between the bend and the collar
coll_d     = shell_h - 2;                  // the collar, front-back: the fitting's depth
// the stem rises straight, bends back through `tilt`, runs straight into the
// collar: solve its first straight run from head_h
arc_rise = stem_r * sin_t;
arc_back = stem_r * (1 - cos_t);
top_run  = stem_top_l + collar_tap + collar_h;
stem_l1  = head_h - base_h - arc_rise - top_run * cos_t;
assert(stem_l1 >= 0, "head_h is too low for this stem; raise it or tighten stem_r");
S = [0, 0, base_h + stem_l1];              // where the bend starts
A = S + [0, arc_back, arc_rise];           // where it ends
T = A + up * top_run;                      // the fitting's flat, centre

function case_pt(p) = [-p[0], p[1] * sin_t + p[2] * cos_t, p[1] * cos_t - p[2] * sin_t] + P;
P = T - [0, -r_flat * sin_t + fit_zc * cos_t, -r_flat * cos_t - fit_zc * sin_t];

module place_case() {
  multmatrix([[-1, 0,      0,      P[0]],
              [ 0, sin_t,  cos_t,  P[1]],
              [ 0, cos_t, -sin_t,  P[2]],
              [ 0, 0,      0,      1  ]]) children();
}

// ---------------------------------------------------------------- the stem

// Straight up, the bend, straight into the collar. The three pieces meet in
// exactly the same circle (same plane, same 64 vertices): the bend is one
// swept tube, not a chain of hulls -- chained hulls met edge-to-edge and left
// non-manifold edges in the exported mesh.
module stem_path(d, ext = 0) {
  translate([0, 0, -ext]) cylinder(d = d, h = S[2] + ext, $fn = 64);
  // the bend: a torus section about an axis along x through (0, stem_r, S.z);
  // its local x (radial) is world -y, local y (sweep) world +z
  multmatrix([[0, 0, -1, 0], [-1, 0, 0, stem_r], [0, 1, 0, S[2]], [0, 0, 0, 1]])
    rotate_extrude(angle = tilt, $fn = 360) translate([stem_r, 0]) circle(d = d, $fn = 64);
  translate(A) rotate([-tilt, 0, 0]) cylinder(d = d, h = top_run + ext, $fn = 64);
}

// the collar, in the fitting's frame: z = 0 the flat under the can, going
// down; an ellipse, fit_w across and coll_d front-back, tapering onto the stem
module collar_local() {
  difference() {
    union() {
      hull() {
        translate([0, 0, -collar_h]) linear_extrude(collar_h)
          scale([1, coll_d / fit_w]) circle(d = fit_w, $fn = 96);
        translate([0, 0, -collar_h - collar_tap]) cylinder(d = stem_od, h = 0.01, $fn = 64);
      }
      // the locating key: a boss round each screw, chamfered to lead in, that
      // drops into its socket in the fitting -- the head finds its place
      // (square, centred, not twisted) before the screws go in
      for (sx = [-1, 1]) translate([sx * fit_screw_x, 0, -0.01]) {
        cylinder(d = key_d, h = key_h - 0.4 + 0.01, $fn = 48);
        translate([0, 0, key_h - 0.4]) cylinder(d1 = key_d, d2 = key_d - 0.8, h = 0.4, $fn = 48);
      }
    }
    // the funnel: the slot's footprint at the top, narrowing into the bore,
    // so a plug hanging anywhere along the slot drops into the stem
    hull() {
      translate([-chin_w / 2, -funnel_l, -0.01]) cube([chin_w, 2 * funnel_l, 1]);
      translate([0, 0, -collar_h - collar_tap - 0.5]) cylinder(d = stem_bore, h = 0.01, $fn = 64);
    }
    // pilots for the M3s that come down from inside the can (blind: the
    // collar's outside stays whole)
    for (sx = [-1, 1]) translate([sx * fit_screw_x, 0, -10])
      cylinder(d = m3_pilot, h = 10 + key_h + 0.01, $fn = 24);
  }
}

module place_fitting() {
  // the fitting's frame: origin T, z along `up` (into the head), x = world x
  multmatrix([[1, 0,      0,     T[0]],
              [0, cos_t,  sin_t, T[1]],
              [0, -sin_t, cos_t, T[2]],
              [0, 0,      0,     1  ]]) children();
}

edge_r  = 4;
flare_r = 22;                              // where the base flares up into the stem
flare_h = 7;                               // ...and how high: its top stays below
                                           // where the stem has bent back enough
                                           // to leave its edge outside

module base_body() {
  hull() {
    cylinder(r = r_base, h = 0.01);
    translate([0, 0, base_h - edge_r]) rotate_extrude($fn = 160)
      translate([r_base - edge_r, 0]) circle(r = edge_r, $fn = 32);
  }
  // a concave flare from the base's top into the stem
  translate([0, 0, base_h - 0.01]) rotate_extrude($fn = 96) difference() {
    square([flare_r, flare_h]);
    // its top edge ends 0.6 inside the stem, so the two never meet edge-on
    translate([flare_r, flare_h]) scale([(flare_r - stem_od / 2 + 0.6) / flare_h, 1]) circle(r = flare_h, $fn = 48);
  }
}

// the speaker's pocket: in front of the stem, lying flat under the screen
module speaker_pocket_2d(inset = 0) {
  translate([0, spk_cy])
    if (spk_shape == "round") circle(d = spk_x - 2 * inset, $fn = 96);
    else square([spk_x - 2 * inset, spk_y - 2 * inset], center = true);
}

// the shower screen: rings of holes over the base's top. Over the speaker
// they go through; everywhere else they are 1 mm dimples, so the pattern
// reads as one screen.
module screen_holes_2d() {
  for (r = [flare_r + 3 : 3.6 : r_base - edge_r - 1.5]) {
    n = floor(2 * PI * r / 3.6);
    for (i = [0 : n - 1]) rotate(i * 360 / n + r * 7) translate([r, 0]) circle(d = 1.5, $fn = 10);
  }
}

module stem() {
  difference() {
    union() {
      base_body();
      stem_path(stem_od);
      place_fitting() collar_local();
    }
    // the bore, from under the base to the top of the collar
    stem_path(stem_bore, ext = 2);
    // the speaker's pocket, open underneath
    translate([0, 0, -1]) linear_extrude(base_h - screen_t + 1) speaker_pocket_2d();
    // ...with a slot for its screw ears, up from underneath to a roof the
    // ears seat against (the face hangs just under the screen's skin, so the
    // ears' height may be off by spk_ear_ztol / 2 either way), and a pilot
    // over each ear's hole: two
    // M2 self-tappers, driven up from below, hold it
    if (spk_ear_l > 0) {
      translate([-(spk_ear_l / 2 + spk_fit), spk_cy - (spk_ear_w + 1) / 2, -1])
        cube([spk_ear_l + 2 * spk_fit, spk_ear_w + 1, ear_roof + 1]);
      if (spk_pilot > 0) for (sx = [-1, 1])
        hull() for (dx = [-spk_screw_tol, spk_screw_tol])
          translate([sx * spk_screw_sp / 2 + dx, spk_cy, ear_roof - 0.01])
            cylinder(d = spk_pilot, h = spk_pilot_l, $fn = 16);
    }
    // the shower screen
    translate([0, 0, base_h - screen_t - 0.5]) linear_extrude(screen_t + 1)
      intersection() { screen_holes_2d(); speaker_pocket_2d(1.5); }
    translate([0, 0, base_h - 1]) linear_extrude(2)
      difference() { screen_holes_2d(); speaker_pocket_2d(1.5); }
    // channels underneath: the speaker's wire to the bore (the pocket's height:
    // the wire leaves the speaker's edge anywhere up its side), every cable out the back
    translate([-4.5, spk_cy, -1]) cube([9, -spk_cy, base_h - screen_t + 1]);
    hull() {                               // arched where it leaves the base
      translate([-6, 0, -1]) cube([12, r_base + 1, 1]);
      translate([0, 0, 2]) rotate([-90, 0, 0]) cylinder(r = 6, h = r_base + 1, $fn = 32);
    }
    // the knurl round the rim, on its straight side under the rounded edge
    knurl_cut(r_base, 0.6, base_h - edge_r - 0.4, round(2 * PI * r_base / (2 * PI * r_can / flutes)), knurl_d);
    // magnets round the rim; the front pair sit wider, clear of the speaker's ears
    for (m = [[0, 13], [60, 13], [120, 13], [180, 13], [225, 10], [315, 10]])
      rotate([0, 0, m[0]]) translate([r_base - m[1], 0, -0.01])
        cylinder(d = magnet_d, h = magnet_h + 0.01, $fn = 48);
  }
  // ribs that pinch the speaker so it doesn't drop out or buzz: on each side,
  // in front of and behind the ears' slot
  rib_gap = spk_ear_l > 0 ? (spk_ear_w + 1) / 2 + 1 : 0;
  rib_l   = spk_y / 2 - 2 - rib_gap;
  if (spk_shape == "box")
    for (sx = [-1, 1], sy = [-1, 1])
      translate([sx * spk_x / 2 - 0.4, spk_cy + sy * (rib_gap + rib_l / 2) - rib_l / 2, 1])
        cube([0.8, rib_l, base_h - screen_t - 2]);
}

// ---------------------------------------------------------------- views

module speaker_dummy() {
  z0 = spk_face_z - spk_depth;
  translate([0, 0, z0]) linear_extrude(spk_depth) translate([0, spk_cy])
    if (spk_shape == "round") circle(d = spk_d);
    else square([spk_w, spk_h], center = true);
  if (spk_shape == "box" && spk_ear_l > 0)
    translate([0, spk_cy, z0 + spk_depth - spk_ear_z]) difference() {
      cube([spk_ear_l, spk_ear_w, spk_ear_t], center = true);
      for (sx = [-1, 1]) translate([sx * spk_screw_sp / 2, 0, 0]) cylinder(d = 2.2, h = 3, center = true, $fn = 16);
    }
}

// SPRINGS: a loose part between the cover and the board. A ring lies
// against the middle of the cover's inside face; three arms rise from it at
// 45 degrees, running round a circle (not outward, so the whole part stays
// within ~15 mm of the centre and fits any way round), and their round
// pads press the board's flat back plate. Locking the cover squashes them
// `spring_preload`, which holds the glass against the lip. Prints flat, ring
// down, no supports (the arms' undersides are 45 degrees).
spring_gap  = (shell_h - plug_t) - (lip_t + board_back);  // cover face to board plate
spring_rise = spring_gap - hub_t + spring_preload;         // pad top above the ring
assert(spring_rise > 4, "the board's back plate is too close to the cover for springs");
module springs() {
  tv = spring_t * sqrt(2);                 // vertical thickness of a 45-degree arm
  da = 2 * asin(spring_rise / (2 * spring_r));   // the arc an arm's 45-degree run spans
  difference() {
    cylinder(r = spring_r + spring_w / 2 + 1, h = hub_t, $fn = 96);
    translate([0, 0, -1]) cylinder(r = spring_r - spring_w / 2 - 1, h = hub_t + 2, $fn = 96);
  }
  for (i = [0 : 2]) rotate([0, 0, i * 120])
    hull() {
      translate([spring_r, 0, 0]) cylinder(d = spring_w, h = hub_t + tv, $fn = 32);
      rotate([0, 0, da]) translate([spring_r, 0, hub_t + spring_rise - tv])
        cylinder(d = spring_w, h = tv, $fn = 32);
    }
}

// the renders' colours = the multi-colour print's suggested filaments
// -- matched to a WHITE Micra: its white body and stainless steel
c_bezel  = [0.74, 0.75, 0.77];   // silver: the bezel (the machine's steel)
c_body   = [0.95, 0.95, 0.93];   // white: the can, the cover and the base
c_column = [0.74, 0.75, 0.77];   // silver: the stem (and the springs)
c_name   = [0.10, 0.10, 0.11];   // black: the lion, like the screen's glass

// exact = draw the multi-colour pieces (render()ed: OpenSCAD's quick preview
// can't colour an intersection cleanly, so this takes a few minutes the first
// time); otherwise each part in one colour, quick
module head_assembly(exact = false) {
  if (exact) {
    color(c_bezel) render() shell_bezel();
    color(c_body) render() shell_can();
    translate([0, 0, shell_h - plug_t]) {
      color(c_body) render() cover_installed();
      color(c_name) render() cover_name();
    }
  } else {
    color(c_body) shell();
    color(c_body) translate([0, 0, shell_h - plug_t]) cover_installed();
  }
  color([0.02, 0.02, 0.03]) translate([0, 0, lip_t]) cylinder(d = glass_d, h = 1.5);
  // the springs, squashed in place: ring on the cover, pads on the board
  color(c_column) translate([0, 0, shell_h - plug_t]) mirror([0, 0, 1]) springs();
}

module assembly(exact = false) {
  place_case() head_assembly(exact);
  if (exact) { color(c_body) render() stem_base(); color(c_column) render() stem_column(); }
  else color(c_column) stem();
  color("Black") speaker_dummy();
  color("Gainsboro", 0.4) translate([-170, -110, -2]) cube([340, 220, 2]);  // the machine's top
}

if (part == "shell") translate([0, 0, shell_h]) rotate([180, 0, 0]) shell();   // back edge down
else if (part == "cover") cover();
else if (part == "springs") springs();
else if (part == "stem" || part == "mount") stem();
else if (part == "fit" || part == "gauge") fit_slice();
else if (part == "head") head_assembly();
// multi-colour pieces, in the same print orientation as their whole parts
else if (part == "shell_bezel") translate([0, 0, shell_h]) rotate([180, 0, 0]) shell_bezel();
else if (part == "shell_can") translate([0, 0, shell_h]) rotate([180, 0, 0]) shell_can();
else if (part == "cover_name") cover_name();
else if (part == "stem_base") stem_base();
else if (part == "stem_column") stem_column();
else if (part == "colours") assembly(exact = true);   // the docs' renders
else if (part == "none") ;                   // for files that include this one
else assembly();
echo(str("gauge: base ", base_d, " x ", base_h, " mm, speaker at y ", spk_cy, "; fitting ", head_h, " mm above the machine; top ",
         round(case_pt([0, r_bezel, 0])[2]), " mm; first straight run ", stem_l1, " mm"));
