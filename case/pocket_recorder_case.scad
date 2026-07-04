// ============================================================
// Pocket Voice Recorder — parametric two-part case
// For: ELEGOO ESP32 DevKit (38-pin), INMP441, micro-SD SPI
//      module, 0.96" SSD1306 OLED, 3x 6mm tactile buttons,
//      LiPo ~1000 mAh + TP4056 charger.
//
// Print (Bambu Lab): PETG or PLA, 0.2 mm layers, no supports.
// Lid prints face down, body prints open side up.
// Set `part` below, render (F6), export STL.
// ============================================================

part = "both";   // "bottom" | "lid" | "both" (both = preview side by side)

$fn = 48;

// ---------------- Main dimensions (mm) ----------------
inner_l = 92;          // internal length
inner_w = 52;          // internal width
inner_h = 22;          // internal depth of bottom shell
wall    = 2.0;
corner_r = 4;
lid_t   = 2.0;         // lid plate thickness
lip_h   = 3;           // lid lip that drops into the body

outer_l = inner_l + 2*wall;
outer_w = inner_w + 2*wall;

// ---------------- Components ----------------
// ESP32 DevKit (ELEGOO, 38-pin)
esp_l = 56;  esp_w = 28.5;
esp_standoff_h = 5;            // clearance for pins/wires under the board
esp_pos = [3, 2];              // from internal front-left corner

// LiPo battery pocket (1000 mAh typical: 50 x 34 x 7)
bat_l = 52;  bat_w = 36;  bat_h = 8;
bat_pos = [3, inner_w - bat_w - 2];

// OLED 0.96" module: 27 x 27, screen window 26 x 15,
// mounting holes 23.5 x 23.5 apart, screen offset ~5 from top edge
oled_win = [26, 15];
oled_hole_pitch = 23.5;
oled_center = [24, inner_w/2 + 10];   // on the lid (x from front, y)

// Buttons: 6x6 mm tactile; lid holes fit round caps
btn_hole_d = 7.5;
btn_spacing = 16;
btn_row_center = [24, inner_w/2 - 14];

// Mic port: grid of small holes over the INMP441 (glued under the lid)
mic_center = [70, inner_w/2 + 16];

// USB-C cutout in the front wall, aligned with the ESP32 connector
usb_w = 13;  usb_h = 8;
usb_z = esp_standoff_h + 1;    // bottom of cutout above floor
usb_y = esp_pos[1] + esp_w/2;  // centered on the board

// Lid screws: M2 self-tapping into corner posts
screw_d = 1.8;                 // pilot hole
post_d = 6;

// ============================================================
// Helpers
// ============================================================
module rbox(l, w, h, r) {
  hull()
    for (x = [r, l - r], y = [r, w - r])
      translate([x, y, 0]) cylinder(h = h, r = r);
}

module corner_posts(h, hole_depth) {
  for (x = [post_d/2, inner_l - post_d/2],
       y = [post_d/2, inner_w - post_d/2])
    translate([x, y, 0]) difference() {
      cylinder(h = h, d = post_d);
      translate([0, 0, h - hole_depth]) cylinder(h = hole_depth + 0.1, d = screw_d);
    }
}

// ============================================================
// Bottom shell
// ============================================================
module bottom_shell() {
  difference() {
    rbox(outer_l, outer_w, inner_h + wall, corner_r);
    // hollow inside
    translate([wall, wall, wall])
      rbox(inner_l, inner_w, inner_h + 1, corner_r - wall/2);
    // USB-C cutout (front wall, x = 0 side)
    translate([-0.1, wall + usb_y - usb_w/2, wall + usb_z])
      cube([wall + 0.2, usb_w, usb_h]);
  }

  translate([wall, wall, wall]) {
    corner_posts(inner_h, 8);

    // ESP32 standoffs: rails under both long edges of the board
    translate([esp_pos[0], esp_pos[1], 0]) {
      cube([esp_l, 2, esp_standoff_h]);
      translate([0, esp_w - 2, 0]) cube([esp_l, 2, esp_standoff_h]);
    }

    // Battery pocket walls (battery held by friction / foam pad)
    translate([bat_pos[0] - 1.5, bat_pos[1] - 1.5, 0]) difference() {
      cube([bat_l + 3, bat_w + 3, bat_h]);
      translate([1.5, 1.5, -0.1]) cube([bat_l, bat_w, bat_h + 0.2]);
    }
  }
}

// ============================================================
// Lid
// ============================================================
module lid() {
  difference() {
    union() {
      rbox(outer_l, outer_w, lid_t, corner_r);
      // lip that drops into the body opening
      translate([wall + 0.25, wall + 0.25, -lip_h])
        difference() {
          rbox(inner_l - 0.5, inner_w - 0.5, lip_h, corner_r - wall/2);
          translate([1.6, 1.6, -0.1])
            rbox(inner_l - 3.7, inner_w - 3.7, lip_h + 0.2, corner_r - wall);
        }
    }

    // OLED window
    translate([wall + oled_center[0] - oled_win[0]/2,
               wall + oled_center[1] - oled_win[1]/2, -lip_h - 0.1])
      cube([oled_win[0], oled_win[1], lid_t + lip_h + 0.2]);

    // button holes
    for (i = [-1, 0, 1])
      translate([wall + btn_row_center[0] + i*btn_spacing,
                 wall + btn_row_center[1], -0.1])
        cylinder(h = lid_t + 0.2, d = btn_hole_d);

    // mic hole grid (3 x 3, 1.2 mm holes)
    for (dx = [-3, 0, 3], dy = [-3, 0, 3])
      translate([wall + mic_center[0] + dx, wall + mic_center[1] + dy, -0.1])
        cylinder(h = lid_t + 0.2, d = 1.2);

    // corner screw through-holes + countersink
    for (x = [wall + post_d/2, wall + inner_l - post_d/2],
         y = [wall + post_d/2, wall + inner_w - post_d/2])
      translate([x, y, -0.1]) {
        cylinder(h = lid_t + 0.2, d = 2.4);
        translate([0, 0, lid_t - 1.1]) cylinder(h = 1.2, d1 = 2.4, d2 = 4.5);
      }
  }

  // OLED mounting posts (module screwed or hot-glued under the lid)
  for (dx = [-1, 1], dy = [-1, 1])
    translate([wall + oled_center[0] + dx*oled_hole_pitch/2,
               wall + oled_center[1] + dy*oled_hole_pitch/2, -lip_h - 1])
      cylinder(h = lip_h + 1, d = 4);
}

// ============================================================
if (part == "bottom") bottom_shell();
if (part == "lid") translate([0, 0, lid_t]) mirror([0, 0, 1]) lid();
if (part == "both") {
  bottom_shell();
  translate([outer_l + 10, 0, lid_t]) mirror([0, 0, 1]) lid();
}
