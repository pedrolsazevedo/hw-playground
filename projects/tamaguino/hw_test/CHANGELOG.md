# hw_test changelog

## v1 (2026-09-25)

Standing hardware bring-up/diagnostic tool for the ESP32 DevKitV1 +
ST7789V + MPU6050 + 3-button combo used by `tamaguino_st7789v` --
same pins, but writes straight to the real screen (no `GFXcanvas16`
off-screen buffer or 2x upscale blit like the game uses), so it isolates
whether a display problem is in the wiring/SPI itself or specific to the
game's rendering path. Prints live MPU6050 accel/gyro and all 3 button
states both on-screen and over Serial (115200).

Built to debug: the game's splash screen showed as static/garbage on
this board (had previously been confirmed working cleanly, at the exact
same `tft.init()`/rotation, on the ESP32-C3 Super Mini via the
`display/st7789v_240x320` bring-up tool's full-screen color-bar test).

Confirmed on real hardware: MPU6050 OK, sensor values track live
movement correctly. Title/MPU-status/live-values text all rendered
correctly in the screen's center -- but static remained in vertical
lanes along both the left and right edges.

## v2 (2026-09-25)

Dropped `setSPISpeed()` from 40MHz to 10MHz to test a signal-integrity
theory (this board is physically larger, so the breadboard jumpers to it
are likely longer/messier than the compact C3 setup this same panel+code
already rendered edge-to-edge cleanly on). Confirmed on real hardware:
**static persisted unchanged at 10MHz** -- rules out SPI clock speed /
signal integrity as the (sole) cause. Root cause still open; see
`tamaguino_st7789v`'s own CHANGELOG for the current status of this issue.

## v3 (2026-09-25) -- root cause found and fixed

The bug was `tft.init(SCREEN_W, SCREEN_H)` = `tft.init(320, 240)` -- the
already-ROTATED landscape size. The ST7789's `init()` wants the panel's
TRUE NATIVE resolution (240x320 portrait for this panel); `setRotation()`
is what reorients it afterward. Passing the rotated size at `init()` time
made the driver miscalculate its GRAM column addressing, which lines up
exactly with the reported symptom: clean center, static in vertical lanes
at both edges. Every other ST7789V project in this repo already followed
the correct `init(240, 320)` -> `setRotation()` order; this tool (and, it
turned out, `tamaguino_st7789v.ino` itself) just hadn't.

Fixed to `tft.init(240, 320)`. Confirmed on real hardware: **static is
completely gone**. Also fixed a minor layout bug this surfaced -- the B3
button label sat at `y=230` with 16px-tall text on a 240px-tall screen,
clipping its bottom few pixels; moved the whole button row up and made
the layout use `tft.width()`/`tft.height()` instead of hardcoded pixel
constants so it stays correct across rotations.

Added a rotation-picker feature: pressing B1 now cycles
`setRotation(0..3)`, redrawing the full layout and logging
`Rotation -> N (WxH)` on-screen and over Serial each time, so the right
orientation for how the panel is physically mounted can be found by eye
instead of guessed and re-flashed each time. **Confirmed correct:
rotation 1 (320x240 landscape)** -- the same value already used by
`tamaguino_st7789v.ino`, so no pin/rotation mismatch between the two.

## v4 (2026-09-25)

Added the 3 hotkey buttons `tamaguino_classic` introduced (GPIO27/14/4)
so all 6 buttons on the final wiring can be confirmed with one tool --
B1/B2/B3 keep their original roles (B1 also cycles rotation), B4/B5/B6
just show up/down state on-screen and over Serial (this tool doesn't
trigger any actions for them, unlike in the actual game). Button rows
split into two lines (B1/B2/B3 then B4/B5/B6) to fit; the separator
line and layout moved up accordingly.

Compiles clean at 24% flash usage. Flashed to the DevKitV1 over COM6,
hash-verified.
