// ============================================================
// ST7789V 240x320 display bring-up / test-pattern tool
// ESP32-C3 + Estardyn 2.0" ST7789V 240x320 SPI IPS TFT
// Standalone project -- no sensor, no WiFi, just a cycling set of test
// patterns for diagnosing wiring/orientation/offset/color-order issues on
// a new display before trusting it in a real project. Same init as
// projects/weather/clock_weather_tft (confirmed working on real hardware);
// see projects/display/<model>/ for other panels.
// ============================================================
// Libraries (install via Arduino IDE Library Manager):
//   - Adafruit ST7735 and ST7789 Library
//   - Adafruit GFX Library
// ============================================================

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

// Same pins as projects/weather/clock_weather_tft and
// projects/sensors/mpu6050/mpu6050_bargraph -- avoids GPIO12-17 (reserved for
// this ESP32-C3 module's internal SPI flash), see
// .claude/skills/hardware-and-tools/SKILL.md
#define TFT_MOSI 6
#define TFT_SCLK 7
#define TFT_CS   10
#define TFT_DC   2
#define TFT_RST  3
// no backlight pin -- confirmed on this exact module (see
// clock_weather_tft's CHANGELOG v2): BLK is wired on internally, always on.

#define TFT_W 240
#define TFT_H 320

// If patterns look mirrored/rotated/offset, try changing this to 1, 2, or
// 3 and reflashing -- printed over Serial at boot so you know what's active.
#define TFT_ROTATION 0

// The (cs, dc, mosi, sclk, rst) constructor picks Adafruit_SPITFT's
// bit-banged SOFTWARE SPI path, not hardware SPI -- measured on this same
// panel (in glass_cockpit_st7789v) at ~46us/pixel, regardless of
// setSPISpeed(). The (SPIClass*, cs, dc, rst) constructor selects real
// hardware SPI; ESP32-C3's SPI peripheral still remaps to any GPIO via
// SPI.begin() in setup(), so the wiring is unchanged.
Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);

#define PATTERN_INTERVAL_MS 3000
unsigned long lastSwitch = 0;
int patternIndex = 0;
#define NUM_PATTERNS 6

void setup() {
  Serial.begin(115200);
  delay(200);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(TFT_W, TFT_H);
  tft.setSPISpeed(40000000);
  tft.setRotation(TFT_ROTATION);
  tft.fillScreen(ST77XX_BLACK);

  Serial.printf("ST7789V test tool -- tft.init(%d,%d), rotation=%d, actual %dx%d\n",
                TFT_W, TFT_H, TFT_ROTATION, tft.width(), tft.height());
  Serial.println("Cycling patterns every 3s. Watch this log to match what's on screen.");

  drawPattern(0);
}

void loop() {
  unsigned long now = millis();
  if (now - lastSwitch >= PATTERN_INTERVAL_MS) {
    patternIndex = (patternIndex + 1) % NUM_PATTERNS;
    lastSwitch = now;
    drawPattern(patternIndex);
  }
  delay(20);
}

void drawPattern(int idx) {
  tft.fillScreen(ST77XX_BLACK);
  switch (idx) {
    case 0: Serial.println("[pattern 0] color bars: RED GREEN BLUE WHITE"); patternColorBars(); break;
    case 1: Serial.println("[pattern 1] solid RED");   tft.fillScreen(ST77XX_RED);   break;
    case 2: Serial.println("[pattern 2] solid GREEN"); tft.fillScreen(ST77XX_GREEN); break;
    case 3: Serial.println("[pattern 3] solid BLUE");  tft.fillScreen(ST77XX_BLUE);  break;
    case 4: Serial.println("[pattern 4] border + corner labels + crosshair"); patternBorderCorners(); break;
    case 5: Serial.println("[pattern 5] checkerboard grid"); patternCheckerboard(); break;
  }
}

// 4 vertical strips: RED / GREEN / BLUE / WHITE, left to right. Confirms
// color-channel wiring/order and that the panel isn't just glowing white.
void patternColorBars() {
  int w = tft.width() / 4;
  tft.fillRect(0 * w, 0, w, tft.height(), ST77XX_RED);
  tft.fillRect(1 * w, 0, w, tft.height(), ST77XX_GREEN);
  tft.fillRect(2 * w, 0, w, tft.height(), ST77XX_BLUE);
  tft.fillRect(3 * w, 0, w, tft.height(), ST77XX_WHITE);
}

// A 1px border exactly at the panel edges (0,0)-(w-1,h-1), corner labels,
// and a center crosshair. A wrong colstart/rowstart offset shows up as
// the border being cut off or shifted from the true screen edge; wrong
// rotation shows up as labels being in the wrong corner or mirrored.
void patternBorderCorners() {
  tft.drawRect(0, 0, tft.width(), tft.height(), ST77XX_WHITE);

  tft.setTextSize(2);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(4, 4);
  tft.print("TL");
  tft.setCursor(tft.width() - 28, 4);
  tft.print("TR");
  tft.setCursor(4, tft.height() - 20);
  tft.print("BL");
  tft.setCursor(tft.width() - 28, tft.height() - 20);
  tft.print("BR");

  int cx = tft.width() / 2, cy = tft.height() / 2;
  tft.drawFastHLine(cx - 16, cy, 32, ST77XX_CYAN);
  tft.drawFastVLine(cx, cy - 16, 32, ST77XX_CYAN);
}

// Alternating 16x16 black/white squares across the full panel -- makes
// pixel-level corruption, tearing, or partial-refresh glitches obvious.
void patternCheckerboard() {
  int cell = 16;
  for (int y = 0; y < tft.height(); y += cell) {
    for (int x = 0; x < tft.width(); x += cell) {
      bool on = ((x / cell) + (y / cell)) % 2 == 0;
      tft.fillRect(x, y, cell, cell, on ? ST77XX_WHITE : ST77XX_BLACK);
    }
  }
}
