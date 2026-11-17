# glass_cockpit_st7789v changelog

## v1 (2026-09-22)

Ported from `../glass_cockpit/glass_cockpit.ino` (round GC9A01 + generic
ESP32 + TFT_eSPI + register-level "MPU6050 by Electronic Cats" library)
to this repo's actual hardware and library conventions, reusing the same
ESP32-C3 Super Mini + ST7789V + MPU6050 already proven working in
`projects/sensors/mpu6050/mpu6050_bargraph`:

- `Adafruit_ST7789` (sketch-local pin config) instead of `TFT_eSPI`,
  which needs the library's own header file edited per display -- same
  reasoning as `clock_weather_tft`'s original library choice.
- `Adafruit_MPU6050` (physical units: m/s^2 accel, rad/s gyro) instead of
  the raw-register library. `atan2`-based pitch/roll math is unaffected
  (it's a ratio either way); gyro rates convert rad/s -> deg/s to match
  the original's `/131.0` raw-register scaling.
- `GFXcanvas16` (Adafruit_GFX) in place of `TFT_eSprite` -- same
  flicker-free full-frame double-buffering (fill off-screen, push once
  via `tft.drawRGBBitmap()`), different library. ~150KB canvas buffer,
  comfortably inside the ~312KB heap this board reports available.
- Landscape (`rotation(1)`, 320x240) instead of the original's round
  240x240 -- lands on exactly the same geometry the original project's
  `DISPLAY_SQUARE` branch already assumed, so none of the layout math
  (pitch ladder position, bank indicator scale, etc.) needed to change.
- No PWM backlight day/night dimming -- this module has no BLK pin
  (confirmed on the same hardware in `clock_weather_tft`'s v2), unlike
  the original project's `TFT_BL_PIN` setup.
- Shows a "MPU6050 not found" screen instead of a blank hang if
  `mpu.begin()` fails, matching this session's established pattern
  (`mpu6050_bargraph`, `gps_neo_m10`) rather than the original's silent
  `while(1)`.
- Round-display circular clipping (`IS_ROUND`) dropped entirely --
  not applicable to this rectangular panel.

Compiles clean at 27% flash usage. Rendering logic (horizon fill, bank
indicator, pitch ladder, aircraft symbol, HUD) ported as-is and verified
against a Python-rendered preview at sample pitch/roll values before
touching real hardware.

## v2 (2026-09-22)

Fixed a visible top-to-bottom "wipe" during every frame update, flashed
and confirmed on real hardware. Cause: `Adafruit_SPITFT`'s default SPI
clock is a conservative 16MHz, and pushing the full 320x240x16bpp frame
(~150KB) via `drawRGBBitmap()` at that speed takes ~77ms -- long enough
that the panel visibly draws in top-to-bottom as pixels stream over SPI,
not an actual clear step. Added `tft.setSPISpeed(40000000)` right after
`tft.init()`, cutting the push to ~31ms. Can go higher if the breadboard
wiring holds up without pixel corruption at higher clock rates.

## v3 (2026-09-22)

Fixed a diverging complementary filter -- the artificial horizon would
pin to an extreme (all-sky or all-ground) within about a second and stop
visibly reacting to further tilting, looking like the MPU6050 wasn't
working at all. Added temporary Serial debug output
(`accel raw / accelP / accelR / gyroP / gyroR / filtP / filtR` every
250ms) and confirmed on real hardware that raw accelerometer readings
were responding fine to movement, but `filtP`/`filtR` ran away to
thousands of degrees (`-17.0` -> `-838.2` -> `-2091.4` in under a
second). Root cause: the filter is ~95% self-referential
(`ALPHA=0.95`) with no bounds -- a single stalled frame (slow render, an
I2C hiccup) injects a `gyroRate * dt` jump that barely decays and
compounds on the next stall, and there was nothing to catch a runaway
regardless of cause.

- Capped `dt` at 0.1s before it feeds the integrator, so one slow frame
  can't inject an outsized jump.
- Clamped the final `filteredPitch`/`filteredRoll` to +/-90 deg /
  +/-180 deg after every update, so the estimate can't run away to
  thousands of degrees no matter what causes a spike -- relevant for the
  original project's actual car-dashboard use case too (bumps, engine
  vibration, a shaky mount), not just this bring-up session.

Confirmed on real hardware: `filtP`/`filtR` now move smoothly and stay
bounded, converging toward the accelerometer's steady-state reading
instead of exploding. Debug Serial output left in place (250ms
interval) since it's cheap and useful for any future tuning of `ALPHA`
or the clamp bounds.

## v4 (2026-09-22)

The v2 SPI-clock fix turned out not to be the real problem. Added
`render`/`push`/`total` frame-timing instrumentation (`micros()` around
the canvas fill and the display push) and measured **push=3527ms** on
real hardware -- not the ~31ms v2's math predicted. Root cause: the
`Adafruit_ST7789(cs, dc, mosi, sclk, rst)` constructor selects
`Adafruit_SPITFT`'s bit-banged SOFTWARE SPI path, not hardware SPI --
`setSPISpeed()` barely affects it, since it's GPIO-toggle-bound
(~46us/pixel, consistent with `digitalWrite()`-speed bit-banging), not
clock-bound. Switching to the `Adafruit_ST7789(&SPI, cs, dc, rst)`
constructor selects real hardware SPI; ESP32-C3's SPI peripheral can
still remap onto any GPIO (`SPI.begin(sck, -1, mosi, cs)` before
`tft.init()`), so the wiring itself didn't need to change.

Also swapped `drawRGBBitmap()` (a generic `Adafruit_GFX` convenience
function that addresses and writes one pixel at a time, even on
hardware SPI) for `startWrite()`/`setAddrWindow()`/`writePixels()` --
`Adafruit_SPITFT`'s actual bulk-transfer path, one continuous SPI burst
for the whole buffer instead of 76,800 individually-addressed writes.

Confirmed on real hardware: push dropped from 3527ms to 41ms. Combined
with v2's clock bump (now actually effective), total frame time went
from ~3551ms to ~65ms (~15fps) -- this is the fix that actually resolved
the "doesn't move in real time" symptom; v2 alone hadn't touched the
real bottleneck.

## v5 (2026-09-22)

Redesigned the display from a general-aviation "six-pack" artificial
horizon (filled blue-sky/brown-ground regions, GA-style aircraft symbol
and bank triangle) to a fighter-jet HUD style, per direction from the
user: green line-art on black (no fills, like a real HUD combiner glass
that can't paint solid color over the real world), a pitch ladder with
climb/dive wingtip ticks that rotates with roll around a screen-fixed
boresight reticle, and a bank-angle arc at top with a pointer -- classic
F-16/F-18-style ADI. Verified against a Python-rendered preview before
touching firmware.

- `drawPitchLadder(pitch, roll)`: rungs every 10 deg from -90 to +90,
  horizon line has a center gap so it doesn't obscure the reticle,
  wingtip ticks point up (climb) or down (dive), each rung labeled at
  both ends. The whole ladder rotates around center via a new
  `rotatePoint()` helper -- this is what makes it *look* like a HUD
  instead of a GA gauge.
- `drawReticle()`: small fixed circle + tick marks at boresight, doesn't
  rotate with roll (real HUD aiming symbology stays screen-fixed).
  Replaces the old GA-style green aircraft silhouette.
- `drawBankScale()`: same idea as the original's bank indicator, restyled
  as a thin arc (Adafruit_GFX has no arc primitive, so it's drawn as
  short line segments) with a small pointer riding it, instead of a
  filled white triangle over a straight tick strip.
- `drawReadout()`: corner-mounted `P`/`R` text, HUD green instead of
  white.

Removing the full-screen sky/ground pixel fill (now nothing but lines)
also cut render time from 24ms to 4ms -- total frame time from v4's
~65ms down to ~46ms (~22fps). Combined with the v4 hardware-SPI fix,
this is roughly a 77x improvement over the original v1-v3 baseline
(~3551ms -> ~46ms per frame).

## v6 (2026-09-22)

Two follow-up fixes from user feedback after v5:

- **"Too slow"**: not a frame-rate problem (v4/v5 already got that to
  ~46-65ms/frame) -- the complementary filter's `ALPHA=0.95` (carried
  over unchanged from the original ported project) made the estimate
  ~95% self-referential per frame, so error only decayed 5%/frame. A
  50deg step took ~3.5s to settle to within 1deg, which reads as
  sluggish regardless of how fast the display itself updates. Dropped to
  `ALPHA=0.8` -- still smooths MPU6050 noise/vibration, settles roughly
  4x faster. Confirmed on real hardware: `filtP`/`filtR` now reach and
  hold a steady value matching `accelP`/`accelR` closely, rather than
  visibly trailing behind it.
- **Wanted the sky/ground colors back**: v5's HUD redesign went with
  pure black-background line art (a true see-through HUD combiner can't
  paint solid color over the real world), but most real HUDs/PFDs
  actually keep a colored attitude backdrop behind the green ladder
  symbology -- only the combiner glass itself is colorless. Added
  `drawSkyGround()` back, using `GFXcanvas16::drawFastVLine()` (a direct
  buffer-write loop) rather than the original ported version's per-pixel
  `drawPixel()` double loop -- that per-pixel approach was the single
  biggest render cost before the v5 rewrite removed it entirely, so
  bringing the fill back needed a cheaper way to do it. Shares a new
  `PIXELS_PER_DEG` constant with the ladder so the fill boundary and the
  0deg horizon rung line up exactly.

Confirmed on real hardware: render rose only 4ms -> 11ms for the fill
(not back to the original 24ms), total frame time ~52ms (~19fps).
Preview-rendered in Python against sample pitch/roll before touching
firmware to confirm the combined look (colored fill + green ladder
overlay) before flashing.

## v7 (2026-09-24)

Fixed left/right bank rendering mirrored -- confirmed on real hardware
that banking one way visually rendered the horizon/ladder rotating the
other way. This was a screen-space rotation-direction issue, not a
sensor or filter bug (the filter's sign convention was already validated
against real accelerometer readings back in v3). Fixed by negating roll
only at the render boundary -- `drawFrame()` now computes a local
`displayRoll = -roll` and passes that into `drawSkyGround()`,
`drawPitchLadder()`, `drawBankScale()`, and `drawReadout()`, leaving
`filteredRoll` and its Serial debug log in their original, already-
validated sign convention untouched.
