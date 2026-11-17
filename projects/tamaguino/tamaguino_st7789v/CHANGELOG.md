# tamaguino_st7789v changelog

## v1 (2026-09-25)

Ported from https://github.com/pedrolsazevedo/Tamaguino (the
`Tamaguino-WifiKit32` variant, by Alojz Jakob) to this repo's ESP32-C3
Super Mini + Estardyn ST7789V 240x320 hardware. Fetched the exact source
(`.ino` + `animations.h`) directly rather than relying on a summarized
read, to port from byte-accurate sprite data and game logic.

Game logic, timing, and every pixel coordinate are unchanged from the
original -- the port strategy was deliberately low-risk: render into a
`GFXcanvas16` at the ORIGINAL 128x64 logical resolution (matching the
source OLED's dimensions exactly), then `pushCanvas()` does a 2x
nearest-neighbor upscale + hardware-SPI blit to the real 320x240 screen.
This meant none of the original's carefully-tuned animation/menu/layout
math needed touching -- the entire diff is around the rendering target
and a few platform-API changes, not the game itself.

- `Adafruit_ST7789` (hardware SPI, same pin convention as this repo's
  other ST7789V projects) instead of `Adafruit_SSD1306` (128x64
  monochrome OLED over I2C).
- A handful of `drawBitmap`/`fillCircle` calls recolored to specific
  colors (`COL_DINO` green, `COL_APPLE` red, `COL_STEAK` brown, `COL_SUN`
  yellow) instead of flat monochrome; everything else stays `COL_FG`
  (white), the same role `WHITE` played in the original. The
  notification icon also recolored to red (was white) as an actual
  warning color.
- 3 buttons on `INPUT_PULLUP` (active-LOW: `GPIO8`/`GPIO9`/`GPIO20`)
  instead of `INPUT` with an external pulldown resistor -- no external
  resistors needed for a fresh build. Buzzer on `GPIO21`.
- Sound ported to Arduino-ESP32 3.x's pin-based `ledc` API
  (`ledcAttach`/`ledcWriteTone(pin, ...)`) -- the original's
  channel-based `ledcSetup`/`ledcAttachPin` no longer exists in this
  installed core version (3.3.11); would not have compiled as-is.
- Death-state restart uses `ESP.restart()` instead of the original's
  watchdog-timeout hack (deliberately starving `esp_task_wdt` to force a
  reboot) -- simpler and no longer needs the `esp_task_wdt.h`/
  `esp_int_wdt.h` includes at all.
- Dropped the original's GPIO13 notification LED -- not exposed on this
  board's header; the on-screen notification icon already conveys the
  same thing.

Compiles clean at 28% flash usage (374KB / 1.31MB partition). The idle
walking scene was rendered in Python from the exact same sprite bytes
(decoding the PROGMEM bitmap format by hand) and confirmed to look
correct -- mountains, sun, green dino, checkered grass -- before
touching real hardware. Not yet flashed: buttons and a buzzer are new
hardware for this board (previously wired for `mpu6050_bargraph` /
`glass_cockpit_st7789v`, both of which used the MPU6050 instead) --
see `wiring_esp32c3_tamaguino.png`.

## v2 (2026-09-25)

Added motion-based interactions via the MPU6050 -- not in the original
game at all. Shaking the board makes the pet dance (happiness boost);
dropping it (free-fall followed by a hard landing) triggers a "hurt"
reaction (health/happiness penalty).

- I2C moved to GPIO4(SDA)/GPIO5(SCL) -- GPIO8/GPIO9 are already buttons
  1/2 in this build (they carry the MPU6050's I2C bus in the *other*
  project on this board, `mpu6050_bargraph`, but that pin pair is taken
  here).
- `checkMotion()` runs once per loop (outside the minigame/sleep, where
  it wouldn't make sense) and does two independent gesture checks:
  - **Drop**: a two-stage check -- sustained near-zero `|accel|` (true
    free-fall reads ~0g on every axis) followed by a landing spike
    within a short window after. Two stages on purpose: an impact spike
    *alone*, with no preceding weightlessness, is just a shake or a tap,
    not a drop.
  - **Shake**: accumulated frame-to-frame jerk in `|accel|` over a short
    decaying window, rather than a single-sample spike, so a deliberate
    shake registers reliably without a single bump misfiring it.
  - A 2s cooldown after either trigger stops a drop's landing shock from
    also registering as a shake, and stops a dance from re-triggering
    itself mid-animation.
- `drawDance()`/`drawHurt()` reuse the existing walk sprites (no new
  art) -- dance bobs the dino and cycles frames briskly with a couple of
  sparkle "notes" popping up; hurt sits the dino still with a small
  jitter and 3 little stars circling its head, the classic cartoon
  "dazed" look.
- Both plug into the existing stat system exactly like every other pet
  interaction already in the game (feeding, discipline, etc.) --
  dancing raises happiness, getting hurt lowers health and happiness,
  including the existing rule that health/happiness/hunger reaching 0
  kills the pet. A drop while already unhealthy CAN kill it -- left
  as-is since that's consistent with how every other stat decrease in
  this game already works, not a special case introduced for this
  feature.

Compiles clean at 30% flash usage. Not yet flashed -- the MPU6050 wiring
is new for this specific pin pair; see the updated
`wiring_esp32c3_tamaguino.png`.

## v3 (2026-09-25)

Migrated from the ESP32-C3 Super Mini to an ESP32 DevKitV1 (DOIT) --
TFT+3 buttons+buzzer+MPU6050 left only 2 spare pins on the C3, and this
board exposes ~25 usable GPIOs instead of ~14. Also picks up a real
hardware FPU and a 240MHz clock (vs the C3's software-float 160MHz
RISC-V) -- a genuine speedup for the motion-detection math and
dance/hurt animations, which lean on `sqrt()`/`sin()`/`cos()` every
frame.

- New pin plan, confirmed against mischianti.org's DOIT ESP32 DEV KIT V1
  pinout diagram (downloaded and read directly -- the article's own text
  didn't include the pin sequence, only the image did) rather than
  guessed from memory: TFT on GPIO23/18/5/17/16 (MOSI/SCLK/CS/DC/RST),
  buttons on GPIO32/33/25, buzzer on GPIO26, MPU6050 I2C on GPIO21/22
  (this chip's classic default I2C pins, labeled SDA/SCL right on the
  board's own silkscreen -- also what the *original* Tamaguino project
  itself uses).
- Compiled with the `esp32:esp32:esp32` FQBN ("ESP32 Dev Module")
  instead of `esp32:esp32:esp32c3:CDCOnBoot=cdc` -- this board has no
  native USB, `Serial` goes out over the onboard CP2102 USB-UART bridge
  instead, so the C3-specific CDC boot flag doesn't apply and isn't
  needed.
- No other code changes -- same `SPI.begin(sck, -1, mosi, cs)` hardware-
  SPI pattern works identically on classic ESP32, and the pin-based
  `ledc` API is unchanged across chip variants within this same
  installed core version.

Confirmed on real hardware: compiles clean at 27% flash (354KB), and
"MPU6050 OK -- shake to dance, drop for a hurt reaction" printed cleanly
at boot -- first successful MPU6050 detection for this project (it never
worked on the C3's GPIO4/GPIO5 pairing, root cause never conclusively
identified before the board migration).

## v4 (2026-09-25) -- fixed the edge-static display bug

Root cause (found via `projects/tamaguino/hw_test`, see that tool's own
CHANGELOG for the full diagnostic trail): `tft.init(REAL_W, REAL_H)` =
`tft.init(320, 240)` was passing the already-ROTATED landscape size to
`init()`, which wants the panel's true NATIVE resolution instead
(240x320 portrait for this panel) -- `setRotation(1)` is what reorients
it to landscape afterward. Every other ST7789V project in this repo
already used the correct `init(240, 320)` -> `setRotation()` order; this
was the one file that didn't, causing a GRAM column-addressing mismatch
that showed up as static in vertical lanes along both screen edges with
a clean center.

Fixed to `tft.init(240, 320)` (the `REAL_W`/`REAL_H` constants themselves
are unchanged -- they're still correctly the landscape 320x240 used for
centering the canvas upscale, that math was never wrong). Also fixed a
stale log string left over from the C3 build (`SDA=GPIO4, SCL=GPIO5` ->
`SDA=GPIO21, SCL=GPIO22`).

Confirmed on real hardware via `hw_test`'s new rotation-picker feature
(press B1 to cycle `setRotation()` and compare) that rotation 1 is
correct for this panel's physical mount -- matching what this game
already used, so no rotation change was needed here, only the `init()`
fix. Flashed and verified (hash-checked) on the DevKitV1 over COM6.
