# gps_neo_m10 changelog

## v1 (2026-09-22)

Initial bring-up: u-blox NEO-M10 GNSS module (GPS/GLONASS/Galileo/BeiDou)
on UART, parsed via TinyGPSPlus. Serial-only for now -- same "prove the
raw signal first" approach used for the MPU6050 before any display work.

Originally built against the wrong module (NEO-M8N assumed from the
inventory list) at a fixed 9600 baud; corrected once the user confirmed
the actual hardware is a NEO-M10, which resellers/clones commonly ship at
different default UART baud rates (38400 is common for genuine u-blox M10
modules, but varies) -- rather than guess, the sketch now auto-sweeps
candidate baud rates (38400, 9600, 4800, 115200, 57600) every 2.5s and
locks onto whichever one actually yields NMEA characters, using the same
sweep technique built earlier in this project for the Zinwell router's
UART console.

- GPS wired to GPIO20 (ESP RX <- GPS TX) / GPIO21 (ESP TX -> GPS RX),
  this board's own silkscreen-labeled RX/TX pins (default UART0). Free to
  reuse here because `Serial` runs over USB-CDC (`CDCOnBoot=cdc`), not
  the physical UART0 pins. Doesn't collide with the SPI (6/7/10/2/3) or
  I2C (8/9) pins the other sensor project (`mpu6050_bargraph`) uses on
  this same board.
- Prints `chars/sentences/withFix/failedChecksum` counters every second
  regardless of fix state -- lets you confirm the UART wiring and baud
  are actually working before worrying about whether a fix has been
  acquired (which needs open sky and can take a minute or more on cold
  start).
- Once `location.isValid()`, prints lat/lon/altitude/satellite
  count/HDOP/UTC time.

Compiles clean at 23% flash usage. Not yet tested against real
hardware -- wiring and first-fix verification still pending. A GPS fix
needs to be tested outdoors or near a window; indoors it may just show
the "no fix yet" state indefinitely, which is expected, not a fault.

## v2 (2026-09-22)

Added PPS (pulse-per-second) support -- the user's module breaks out a
5th pin (VCC/GND/TXD/RXD/PPS) beyond the basic UART wiring. PPS fires a
precise pulse at the start of every UTC second once the receiver has
enough satellites for time discipline, which often happens *before* a
full position fix -- useful as an earlier "is it actually seeing
satellites" signal than waiting on `location.isValid()`.

- Wired to GPIO4, otherwise unused on this board (freed up when the TFT
  turned out to have no backlight pin).
- Interrupt-driven (`attachInterrupt`, `RISING`) rather than polled, so
  fast/precise pulses aren't missed between loop iterations.
- `printStatus()` now reports pulse count and time since the last pulse
  every second, alongside the existing NMEA/baud diagnostics.

## v3 (2026-09-22)

Fixed the auto-baud lock condition, which was false-locking onto the
first candidate baud almost every time: it gated on raw `charsProcessed()`
volume, but a wrong baud rate still streams a continuous flood of
misframed bytes into `gps.encode()` -- garbage still counts as "chars".
Now gates on `passedChecksum()` actually increasing during the trial
window, i.e. a real valid NMEA sentence was parsed. Confirmed on real
hardware: locks correctly at 9600 baud (so this specific module uses the
classic M8N default, not the 38400 more commonly associated with M10).

Also added a live TFT status screen (satellite count, baud/lock state,
fix state, lat/lon, PPS pulse count) -- the board's ST7789V is shared
with `mpu6050_bargraph`, and this sketch previously left it untouched,
so it just showed a frozen leftover frame from whichever firmware ran
before it. Looked "stuck" even though the sketch itself was working
correctly; now the screen always reflects what this sketch is doing.

Confirmed on real hardware: UART wiring solid, baud lock working,
`sentences` climbing steadily indoors with the module still searching for
a fix (expected -- needs open sky).

## v3 (2026-09-24)

Switched the v2 TFT status screen from software (bit-banged) SPI to real
hardware SPI. The `Adafruit_ST7789(cs, dc, mosi, sclk, rst)` constructor
picks `Adafruit_SPITFT`'s bit-banged path, not hardware SPI -- discovered
and measured in `glass_cockpit_st7789v` at ~46us/pixel (a full-frame push
took 3.5 SECONDS there), regardless of `setSPISpeed()`. Switched to
`Adafruit_ST7789(&SPI, cs, dc, rst)` plus `SPI.begin(sck, -1, mosi, cs)`
in `setup()`, which selects real hardware SPI -- ESP32-C3's SPI
peripheral still remaps onto the same GPIOs, so the wiring is unchanged.
Also added `tft.setSPISpeed(40000000)`, which only actually does
anything once hardware SPI is in use. The GPS/UART logic itself is
untouched. Compiles clean; not yet re-flashed to hardware (only one
board exists and it's currently running `glass_cockpit_st7789v`).

