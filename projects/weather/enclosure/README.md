# ESP32-C3 + OLED Enclosure

Parametric OpenSCAD box for the clock/weather station board + OLED display.
Two-part design: a base with standoff posts for both boards, and a lid with a
cutout window over the OLED, held on by a friction-fit lip (no screws).

![Assembled, exploded view](render_assembled.png)
![USB-C cutout detail](render_usb_cutout.png)

## Current dimensions

Built around these measured parts:
- **ESP32-C3 board**: 25 x 20mm
- **OLED display**: 24.7 x 27 x 13mm (e.g. GME12864-52)

If you're using different boards, open `esp32_oled_box.scad` in
[OpenSCAD](https://openscad.org/) and edit the `PARAMETERS` section at the
top — every dimension is a labeled variable. Two things specifically worth
verifying against your actual OLED module before printing:
- `oled_window_l` / `oled_window_w` — the visible glass cutout size (guessed
  at 22x11mm; check your module's actual display area)
- `esp_component_h` — clearance for the ESP32's shield/header pin height
  (guessed at 6mm)

## Printing

1. Open `esp32_oled_box.scad` in OpenSCAD.
2. Set `render_part = "base";` at the top, then **File → Export → Export as
   STL**.
3. Repeat with `render_part = "lid";`.
4. Print both in PLA, 0.2mm layers, no supports needed.
5. Orient the ESP32-C3 with its USB-C connector facing the cutout in the
   base's short wall.

Or regenerate from the command line:
```
openscad -o base.stl -D 'render_part="base"' esp32_oled_box.scad
openscad -o lid.stl -D 'render_part="lid"' esp32_oled_box.scad
```

`base.stl` / `lid.stl` are gitignored — regenerate them from the `.scad`
source rather than committing the binaries.

## Fit notes

- `tolerance` (default 0.3mm) controls the friction fit everywhere — both the
  lid's lip and the board standoff spacing. If the lid is too tight or loose
  for your printer, adjust this first.
- Boards are held down by friction/standoff posts only, no screws. If you
  want a firmer mount, add M2 self-tapping screw holes through the standoff
  centers (not included in this version).
