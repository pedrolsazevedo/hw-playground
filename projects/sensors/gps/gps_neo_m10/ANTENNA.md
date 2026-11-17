# Antenna options — NEO-M10 (SMA connector)

This module has no built-in antenna and an **SMA connector** (confirmed
against the actual board), so it needs an external active antenna to
receive anything at all. Without one, `sats=0` / no fix is expected
behavior, not a fault -- everything else (UART wiring, baud lock, NMEA
parsing) is already confirmed working on real hardware.

## What to look for

- **Active antenna** (has a built-in LNA) -- the NEO-M10 supplies bias
  voltage (typically 3.3-5V) over the same coax line to power it, which
  is the standard setup for these modules.
- **SMA male** on the antenna's cable end -- breakout boards almost
  always expose an SMA *female* jack, so the antenna needs a male
  connector to mate with it. Worth a quick visual check against the
  board, but true for the large majority of modules.
- **28dB gain** is the standard spec for hobbyist active GPS antennas --
  more than enough for this use.
- **GPS/GNSS L1 band** (1575.42 MHz) -- a plain "GPS" antenna covers
  this fine. No need for a pricier multi-band survey antenna unless
  chasing centimeter-level RTK precision later.
- **Magnetic base + a few meters of cable** is the practical choice --
  keeps the ESP32/module on the desk while the antenna itself goes to a
  window or outdoors for a clear sky view.

## Concrete options

| Source | Product | Notes |
|---|---|---|
| [Adafruit #960](https://www.adafruit.com/product/960) | GPS Antenna, External Active, 3-5V, 28dB, 5m SMA | The classic, widely-used choice for exactly this kind of hobbyist GPS project. |
| [SparkFun](https://www.sparkfun.com/gps-gnss-magnetic-mount-antenna-3m-sma.html) | GPS/GNSS Magnetic Mount Antenna, 3m SMA | Same spec class, shorter cable, another reputable supplier. |
| [PiShop](https://www.pishop.us/product/gps-antenna-external-active-antenna-3-5v-28db-5-meter-sma/) | GPS Antenna, External Active, 3-5V, 28dB, 5m SMA | Same part as the Adafruit listing, alternate stockist. |

Generic "28dB active GPS antenna, magnetic base, SMA" listings (Amazon,
local Brazilian retailers like usinainfo.com.br where the ESP32 board
came from, etc.) are functionally the same part sold by many resellers --
fine to substitute for faster/local shipping, as long as the three specs
above (active, SMA male, GPS/GNSS band) match.
