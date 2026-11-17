// ============================================================
// Glass Cockpit — ESP32-C3 Super Mini + MPU6050 + ST7789V 240x320
// ============================================================
// Ported from ../glass_cockpit/glass_cockpit.ino (round GC9A01 + generic
// ESP32 + TFT_eSPI + register-level MPU6050 library) to this repo's
// actual hardware and library conventions:
//   - Adafruit_ST7789 (sketch-local pin config) instead of TFT_eSPI,
//     which needs the library's own header file edited per display --
//     see clock_weather_tft's CHANGELOG for why that swap was made.
//   - Adafruit_MPU6050 (physical units: m/s^2, rad/s) instead of the
//     "MPU6050 by Electronic Cats" raw-register library.
//   - Adafruit_GFX's GFXcanvas16 in place of TFT_eSprite -- same
//     flicker-free double-buffering, different library.
//   - This board's own SPI/I2C pins, not the original's ESP32 DevKit
//     GPIO18/23/21/22 (which don't even exist on the C3).
//
// Same physical wiring as projects/sensors/mpu6050/mpu6050_bargraph --
// see that project's wiring_esp32c3_st7789v_mpu6050.png (this sketch
// doesn't duplicate that diagram since the connections are identical).
// ============================================================
// Libraries (install via Arduino IDE Library Manager):
//   - Adafruit ST7735 and ST7789 Library
//   - Adafruit GFX Library
//   - Adafruit MPU6050 (pulls in Adafruit Unified Sensor + Adafruit BusIO)
// ============================================================

#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// ============================================================
// TFT — Estardyn ST7789V, 240x320, SPI
// ============================================================
// avoids GPIO12-17 (reserved for this ESP32-C3 module's internal SPI
// flash) -- see .claude/skills/hardware-and-tools/SKILL.md. No backlight
// pin -- confirmed on this exact module: BLK is wired on internally,
// always on, so (unlike the original project) there's no PWM day/night
// dimming here.
#define TFT_MOSI 6
#define TFT_SCLK 7
#define TFT_CS   10
#define TFT_DC   2
#define TFT_RST  3

// The (cs, dc, mosi, sclk, rst) constructor picks Adafruit_SPITFT's
// bit-banged SOFTWARE SPI path, not hardware SPI -- measured at ~3.5s to
// push one full 320x240 frame (~46us/pixel, consistent with GPIO-toggle
// software SPI), regardless of setSPISpeed(). Using the (SPIClass*, cs,
// dc, rst) constructor instead selects real hardware SPI; ESP32-C3's SPI
// peripheral can still remap to any GPIO (see SPI.begin() in setup()),
// so this keeps the exact same wiring as the rest of this repo's ST7789V
// projects while actually running at the configured clock speed.
Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);

// Landscape (rotation 1) so the horizon widget is wider than tall, the
// traditional glass-cockpit aspect -- this also happens to land on
// exactly the same 320x240 geometry the original project's DISPLAY_SQUARE
// branch already assumed, so none of the layout math below needed to
// change from the ported version.
#define SCREEN_W   320
#define SCREEN_H   240
#define CENTER_X   160
#define CENTER_Y   120
#define RADIUS     120  // unused (no round clipping on this rectangular panel)

GFXcanvas16 canvas(SCREEN_W, SCREEN_H);

// ============================================================
// MPU6050 — 6-axis accel + gyro, I2C
// ============================================================
// Same pins as mpu6050_bargraph/gps_neo_m10 on this board.
#define MPU_SDA 8
#define MPU_SCL 9

Adafruit_MPU6050 mpu;
bool mpuOk = false;

// ============================================================
// Colors
// ============================================================
#define COL_BLACK     0x0000
#define COL_DARKGREY  0x7BEF
#define COL_WARN      0x780F
#define COL_HUD_GREEN 0x3FE2  // phosphor HUD green ladder/reticle/readout
#define COL_SKY       0x02DF
#define COL_GROUND    0x5200

float filteredPitch = 0, filteredRoll = 0;
// 0.95 (the original project's value) made the estimate ~95% self-
// referential each frame -- error only decays by 5%/frame, so a 50deg
// step took ~3.5s to settle to within 1deg. That reads as "not real
// time." 0.8 still smooths out MPU6050 accelerometer noise/vibration but
// settles roughly 4x faster.
const float ALPHA = 0.8;
unsigned long lastTime = 0;

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);

  // Remap the hardware SPI peripheral onto our chosen pins before init --
  // MISO is unused by this display (write-only), so -1.
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);

  tft.init(240, 320);
  // Adafruit_SPITFT's default is a conservative 16MHz -- pushing a full
  // 320x240x16bpp frame (~150KB) every loop takes ~77ms at that speed,
  // easily visible as a top-to-bottom "wipe" while it streams in. 40MHz
  // cuts that to ~31ms; go higher only if breadboard wiring holds up
  // without pixel corruption.
  tft.setSPISpeed(40000000);
  tft.setRotation(1);
  tft.fillScreen(COL_BLACK);

  Wire.begin(MPU_SDA, MPU_SCL);
  mpuOk = mpu.begin();
  if (mpuOk) {
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    // Same low-pass idea as the original's MPU6050_DLPF_BW_5 -- filters
    // engine/vehicle vibration out of the tilt reading.
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    Serial.println("Glass Cockpit Ready!");
  } else {
    Serial.println("MPU6050 not found! Check wiring (SDA=GPIO8, SCL=GPIO9).");
  }

  lastTime = millis();
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  if (!mpuOk) {
    drawMpuError();
    delay(500);
    return;
  }

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float dt = (millis() - lastTime) / 1000.0f;
  lastTime = millis();
  // A stalled frame (slow render, I2C hiccup, etc.) would otherwise inject
  // a huge one-shot gyro*dt jump into a filter that's 95% self-referential
  // -- once injected, that error barely decays and compounds further on
  // the next stall. Capping dt bounds the damage from any single frame.
  dt = min(dt, 0.1f);

  // Accel angles -- atan2 is a ratio, so it doesn't matter that this now
  // receives m/s^2 instead of the original's raw register counts.
  float accelPitch = atan2(a.acceleration.y, a.acceleration.z) * 180.0f / PI;
  float accelRoll  = atan2(-a.acceleration.x, a.acceleration.z) * 180.0f / PI;

  // Gyro rates: Adafruit_MPU6050 reports rad/s, convert to deg/s to match
  // the original's math (which assumed raw-register/131.0 -> deg/s).
  float gyroPitch = g.gyro.y * 180.0f / PI;
  float gyroRoll  = g.gyro.x * 180.0f / PI;

  // Complementary filter: fast gyro + slow accel correction
  filteredPitch = ALPHA * (filteredPitch + gyroPitch * dt) + (1 - ALPHA) * accelPitch;
  filteredRoll  = ALPHA * (filteredRoll  + gyroRoll  * dt) + (1 - ALPHA) * accelRoll;
  // Bound the estimate regardless of cause -- a real installation (car
  // vibration, bumps, a shaky test-hold) can still produce a stray large
  // dt or a burst of gyro rate; nothing here should let the angle run
  // away to thousands of degrees the way an unbounded integrator can.
  filteredPitch = constrain(filteredPitch, -90.0f, 90.0f);
  filteredRoll  = constrain(filteredRoll, -180.0f, 180.0f);

  static unsigned long lastDebug = 0;
  if (millis() - lastDebug >= 250) {
    lastDebug = millis();
    Serial.printf("accel raw x=%6.2f y=%6.2f z=%6.2f | accelP=%6.1f accelR=%6.1f | gyroP=%6.1f gyroR=%6.1f | filtP=%6.1f filtR=%6.1f\n",
                  a.acceleration.x, a.acceleration.y, a.acceleration.z,
                  accelPitch, accelRoll, gyroPitch, gyroRoll, filteredPitch, filteredRoll);
  }

  drawFrame(filteredPitch, filteredRoll);

  delay(20); // ~50Hz
}

void drawMpuError() {
  canvas.fillScreen(COL_BLACK);
  canvas.setTextColor(COL_WARN);
  canvas.setTextSize(2);
  canvas.setCursor(20, SCREEN_H / 2 - 10);
  canvas.print("MPU6050 not found");
  canvas.setTextColor(COL_DARKGREY);
  canvas.setTextSize(1);
  canvas.setCursor(20, SCREEN_H / 2 + 14);
  canvas.print("check wiring: SDA=GPIO8 SCL=GPIO9");
  tft.startWrite();
  tft.setAddrWindow(0, 0, SCREEN_W, SCREEN_H);
  tft.writePixels(canvas.getBuffer(), SCREEN_W * SCREEN_H);
  tft.endWrite();
}

// ============================================================
// RENDERING
// ============================================================
void drawFrame(float pitch, float roll) {
  unsigned long t0 = micros();

  // The sensor/filter math (and its Serial debug log) keeps roll in the
  // sign convention validated earlier -- this flip only corrects which
  // way that value spins the on-screen rotation. Confirmed on real
  // hardware: without it, left/right bank rendered mirrored.
  float displayRoll = -roll;

  drawSkyGround(pitch, displayRoll);
  drawPitchLadder(pitch, displayRoll);
  drawBankScale(displayRoll);
  drawReticle();
  drawReadout(pitch, displayRoll);
  unsigned long t1 = micros();

  // drawRGBBitmap() is a generic Adafruit_GFX convenience function that
  // writes pixel-by-pixel with full SPI addressing overhead PER PIXEL --
  // measured at 3.5 SECONDS for a full frame, not the ~31ms a bulk
  // transfer at 40MHz should take. startWrite/setAddrWindow/writePixels
  // is Adafruit_SPITFT's actual fast path: one continuous SPI burst for
  // the whole buffer instead of 76,800 individually-addressed writes.
  tft.startWrite();
  tft.setAddrWindow(0, 0, SCREEN_W, SCREEN_H);
  tft.writePixels(canvas.getBuffer(), SCREEN_W * SCREEN_H);
  tft.endWrite();
  unsigned long t2 = micros();

  static unsigned long lastTimingPrint = 0;
  if (millis() - lastTimingPrint >= 250) {
    lastTimingPrint = millis();
    Serial.printf("render=%lums push=%lums total=%lums\n",
                  (t1 - t0) / 1000, (t2 - t1) / 1000, (t2 - t0) / 1000);
  }
}

// Fixed reference: pixels-per-degree of pitch, shared by the sky/ground
// fill and the ladder so a rung visually sits right on the fill boundary.
#define PIXELS_PER_DEG 4.0f

// Solid sky/ground fill behind the ladder -- the fighter-HUD line-art
// alone read as "too bare"; most real HUDs/PFDs still show this colored
// backdrop behind the green symbology, it's only a true see-through
// combiner glass that wouldn't. Uses drawFastVLine (GFXcanvas16's direct
// buffer-write loop) rather than per-pixel drawPixel() -- the original
// ported version's per-pixel double loop was the single biggest render
// cost before the HUD rewrite removed it; this brings the fill back
// without reintroducing that cost.
void drawSkyGround(float pitch, float roll) {
  float rollRad = roll * PI / 180.0f;
  float sinR = sin(rollRad), cosR = cos(rollRad);

  for (int x = 0; x < SCREEN_W; x++) {
    int dx = x - CENTER_X;
    int horizonY = CENTER_Y + (int)(dx * sinR + (pitch * PIXELS_PER_DEG) * cosR);
    horizonY = constrain(horizonY, 0, SCREEN_H);
    if (horizonY > 0) canvas.drawFastVLine(x, 0, horizonY, COL_SKY);
    if (horizonY < SCREEN_H) canvas.drawFastVLine(x, horizonY, SCREEN_H - horizonY, COL_GROUND);
  }
}

// Rotates a point (x,y), relative to screen center, by roll degrees and
// returns absolute screen coordinates. This is what makes the whole
// ladder assembly rotate around the fixed center reticle as the roll
// filter updates -- the defining look of a fighter HUD, versus a GA
// six-pack's small separate bank pointer.
void rotatePoint(float x, float y, float rollDeg, int &outX, int &outY) {
  float r = rollDeg * PI / 180.0f;
  float cs = cos(r), sn = sin(r);
  outX = CENTER_X + (int)(x * cs - y * sn);
  outY = CENTER_Y + (int)(x * sn + y * cs);
}

// Classic fighter-HUD pitch ladder: horizon line with a center gap (so it
// doesn't obscure the reticle), rungs every 10 deg with wingtip ticks
// pointing toward the sky for climb lines / toward the ground for dive
// lines, labeled at each end. The whole assembly rotates with roll.
#define LADDER_GAP    22
#define LADDER_HALF_W 45
#define LADDER_TICK   7

void drawPitchLadder(float pitch, float roll) {
  for (int deg = -90; deg <= 90; deg += 10) {
    float y = -(deg - pitch) * PIXELS_PER_DEG;
    if (fabs(y) > 100) continue;

    if (deg == 0) {
      int x0, y0, x1, y1;
      rotatePoint(-LADDER_HALF_W * 2, y, roll, x0, y0);
      rotatePoint(-LADDER_GAP, y, roll, x1, y1);
      canvas.drawLine(x0, y0, x1, y1, COL_HUD_GREEN);
      rotatePoint(LADDER_GAP, y, roll, x0, y0);
      rotatePoint(LADDER_HALF_W * 2, y, roll, x1, y1);
      canvas.drawLine(x0, y0, x1, y1, COL_HUD_GREEN);
      continue;
    }

    bool climbing = deg > 0;
    for (int side = -1; side <= 1; side += 2) {
      int rx0, ry0, rx1, ry1;
      rotatePoint(side * LADDER_GAP, y, roll, rx0, ry0);
      rotatePoint(side * (LADDER_GAP + LADDER_HALF_W), y, roll, rx1, ry1);
      canvas.drawLine(rx0, ry0, rx1, ry1, COL_HUD_GREEN);

      int tx, ty;
      float tickDy = climbing ? -LADDER_TICK : LADDER_TICK;
      rotatePoint(side * (LADDER_GAP + LADDER_HALF_W), y + tickDy, roll, tx, ty);
      canvas.drawLine(rx1, ry1, tx, ty, COL_HUD_GREEN);
    }

    int lx, ly, rx, ry;
    rotatePoint(-(LADDER_GAP + LADDER_HALF_W + 14), y, roll, lx, ly);
    rotatePoint(LADDER_GAP + LADDER_HALF_W + 14, y, roll, rx, ry);
    canvas.setTextColor(COL_HUD_GREEN);
    canvas.setTextSize(1);
    canvas.setCursor(lx - 6, ly - 4);
    canvas.print(abs(deg));
    canvas.setCursor(rx - 6, ry - 4);
    canvas.print(abs(deg));
  }
}

// Fixed boresight reticle -- unlike the pitch ladder, this does NOT
// rotate with roll, matching how a real HUD's aiming symbology stays
// screen-fixed while the horizon moves underneath it.
void drawReticle() {
  canvas.drawCircle(CENTER_X, CENTER_Y, 4, COL_HUD_GREEN);
  canvas.drawFastHLine(CENTER_X - 14, CENTER_Y, 8, COL_HUD_GREEN);
  canvas.drawFastHLine(CENTER_X + 6, CENTER_Y, 8, COL_HUD_GREEN);
  canvas.drawFastVLine(CENTER_X, CENTER_Y - 10, 4, COL_HUD_GREEN);
}

// Screen-fixed bank-angle arc across the top, with a pointer riding it at
// the current roll. Adafruit_GFX has no arc primitive, so the arc itself
// is approximated as short line segments.
#define BANK_ARC_R 100

void drawBankScale(float roll) {
  int prevX = -1, prevY = -1;
  for (int deg = -30; deg <= 30; deg += 2) {
    float a = (-90 + deg) * PI / 180.0f;
    int x = CENTER_X + (int)(BANK_ARC_R * sin(a));
    int y = CENTER_Y - (int)(BANK_ARC_R * cos(a));
    if (prevX >= 0) canvas.drawLine(prevX, prevY, x, y, COL_HUD_GREEN);
    prevX = x;
    prevY = y;
  }

  const int marks[] = {-30, -20, -10, 0, 10, 20, 30};
  for (int b : marks) {
    float a = (-90 + b) * PI / 180.0f;
    int len = (b % 30 == 0) ? 10 : 6;
    int x1 = CENTER_X + (int)(BANK_ARC_R * sin(a));
    int y1 = CENTER_Y - (int)(BANK_ARC_R * cos(a));
    int x2 = CENTER_X + (int)((BANK_ARC_R - len) * sin(a));
    int y2 = CENTER_Y - (int)((BANK_ARC_R - len) * cos(a));
    canvas.drawLine(x1, y1, x2, y2, COL_HUD_GREEN);
  }

  float rollClamped = constrain(roll, -30.0f, 30.0f);
  float a = (-90 + rollClamped) * PI / 180.0f;
  int px = CENTER_X + (int)((BANK_ARC_R - 4) * sin(a));
  int py = CENTER_Y - (int)((BANK_ARC_R - 4) * cos(a));
  canvas.fillTriangle(px, py, px - 5, py - 10, px + 5, py - 10, COL_HUD_GREEN);
}

void drawReadout(float pitch, float roll) {
  canvas.setTextColor(COL_HUD_GREEN);
  canvas.setTextSize(1);
  canvas.setCursor(10, SCREEN_H - 20);
  canvas.printf("P %+05.1f", pitch);
  canvas.setCursor(SCREEN_W - 90, SCREEN_H - 20);
  canvas.printf("R %+05.1f", roll);
}
