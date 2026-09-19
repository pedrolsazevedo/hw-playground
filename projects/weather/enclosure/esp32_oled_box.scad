// ============================================================
// ESP32-C3 + OLED enclosure (parametric)
//
// Two-part box: a base with standoff posts for both boards and
// a lid with a cutout window over the OLED. Lid attaches via a
// friction-fit lip (no screws needed).
//
// HOW TO USE:
//   1. Install OpenSCAD (openscad.org) — free.
//   2. Measure your actual ESP32-C3 board and OLED module, and
//      update the PARAMETERS section below.
//   3. Set `render_part` below to "base" or "lid", then
//      File > Export > Export as STL, once per part.
//   4. Print both in PLA, 0.2mm layers, no supports needed.
//
// Orient the ESP32-C3 board with its USB-C connector facing the
// -X wall (x=0 end) when placing it in the printed base.
// ============================================================

render_part = "preview"; // "base" | "lid" | "preview" (both, exploded)

// ---------- PARAMETERS (measure your parts and adjust) ----------

// General
wall = 2.0;              // wall thickness (mm)
floor_t = 2.0;            // base floor thickness (mm)
lid_t = 2.0;               // lid thickness (mm)
tolerance = 0.3;            // clearance for friction fits (mm) — tune per printer
corner_r = 3;                 // outer corner rounding radius (mm)

// ESP32-C3 board — measured
esp_l = 25;                // length along the USB-C axis (mm)
esp_w = 20;                 // width (mm)
esp_component_h = 6;          // clearance for the metal shield/header pins above the PCB (mm) — VERIFY
esp_standoff_h = 4;             // height of board above the base floor (mm)
usb_w = 9.5;                       // USB-C connector cutout width (mm)
usb_h = 4.0;                          // USB-C connector cutout height (mm)
usb_offset = 5;                          // USB-C center offset from board edge, along width (mm)

// OLED module — measured (24.7 x 27 x 13mm)
oled_l = 27;                // module length (mm)
oled_w = 24.7;                // module width (mm)
oled_component_h = 13;          // total component height incl. glass/header (mm)
oled_standoff_h = 3;               // height of module PCB above the base floor (mm)
oled_window_l = 22;                   // visible glass cutout length in the lid (mm) — VERIFY against your module
oled_window_w = 11;                      // visible glass cutout width in the lid (mm) — VERIFY against your module

// Layout
gap = 4;                  // gap between the ESP32 and OLED footprints (mm)

// ---------- DERIVED (usually no need to touch) ----------
inner_l = esp_l + oled_l + gap + 2 * tolerance;
inner_w = max(esp_w, oled_w) + 2 * tolerance;
box_l = inner_l + 2 * wall;
box_w = inner_w + 2 * wall;
box_h = floor_t + max(esp_standoff_h + esp_component_h, oled_standoff_h + oled_component_h) + 2; // +2mm clearance to lid

oled_origin_x = wall + tolerance + esp_l + gap;
oled_origin_y = wall + (inner_w - oled_w) / 2;

// ---------- MODULES ----------

module rounded_rect(l, w, r, h) {
  hull() {
    for (x = [r, l - r])
      for (y = [r, w - r])
        translate([x, y, 0])
          cylinder(h = h, r = r, $fn = 32);
  }
}

module standoff(d, h) {
  cylinder(h = h, d = d, $fn = 16);
}

module base() {
  difference() {
    rounded_rect(box_l, box_w, corner_r, box_h);

    // hollow interior
    translate([wall, wall, floor_t])
      rounded_rect(inner_l, inner_w, max(corner_r - wall, 0.5), box_h);

    // USB-C cutout — short edge at x=0, over the ESP32 board's connector
    translate([-1, wall + usb_offset, floor_t + esp_standoff_h - 1])
      cube([wall + 2, usb_w, usb_h]);
  }

  // ESP32-C3 corner standoffs
  esp_x = wall + tolerance;
  esp_y = wall + tolerance;
  for (p = [[2, 2], [esp_l - 2, 2], [2, esp_w - 2], [esp_l - 2, esp_w - 2]])
    translate([esp_x + p[0], esp_y + p[1], floor_t])
      standoff(4, esp_standoff_h);

  // OLED corner standoffs
  for (p = [[2, 2], [oled_l - 2, 2], [2, oled_w - 2], [oled_l - 2, oled_w - 2]])
    translate([oled_origin_x + p[0], oled_origin_y + p[1], floor_t])
      standoff(3, oled_standoff_h);
}

module lid() {
  union() {
    difference() {
      rounded_rect(box_l, box_w, corner_r, lid_t);
      // window over the OLED's visible glass area
      translate([
          oled_origin_x + (oled_l - oled_window_l) / 2,
          oled_origin_y + (oled_w - oled_window_w) / 2,
          -1
        ])
        cube([oled_window_l, oled_window_w, lid_t + 2]);
    }
    // friction-fit lip that slides into the base's inner cavity
    lip_h = 3;
    translate([wall + tolerance, wall + tolerance, -lip_h])
      rounded_rect(inner_l - 2 * tolerance, inner_w - 2 * tolerance,
                    max(corner_r - wall, 0.5), lip_h);
  }
}

// ---------- OUTPUT ----------
if (render_part == "base") {
  base();
} else if (render_part == "lid") {
  lid();
} else {
  // exploded preview — not for printing
  base();
  translate([0, 0, box_h + 10])
    lid();
}
