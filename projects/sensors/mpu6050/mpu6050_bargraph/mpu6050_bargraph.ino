// ============================================================
// MPU6050 6-axis bar graph
// ESP32-C3 + Estardyn 2.0" ST7789V 240x320 SPI IPS TFT + MPU6050
// Standalone project -- no WiFi/NTP/weather, just live accel+gyro bars.
// ============================================================
// Libraries (install via Arduino IDE Library Manager):
//   - Adafruit ST7735 and ST7789 Library
//   - Adafruit GFX Library
//   - Adafruit MPU6050 (pulls in Adafruit Unified Sensor + Adafruit BusIO)
// ============================================================

#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// ============================================================
// TFT — Estardyn ST7789V, 240x320, SPI
// ============================================================
// avoids GPIO12-17 (reserved for this ESP32-C3 module's internal SPI
// flash) -- see .claude/skills/hardware-and-tools/SKILL.md. Same init as
// projects/weather/clock_weather_tft and projects/display/st7789v_240x320
// (confirmed working on real hardware).
#define TFT_MOSI 6
#define TFT_SCLK 7
#define TFT_CS   10
#define TFT_DC   2
#define TFT_RST  3
// no backlight pin -- confirmed on this exact module: BLK is wired on
// internally, always on.

#define TFT_W 240
#define TFT_H 320

// The (cs, dc, mosi, sclk, rst) constructor picks Adafruit_SPITFT's
// bit-banged SOFTWARE SPI path, not hardware SPI -- measured on this same
// panel (in glass_cockpit_st7789v) at ~46us/pixel, regardless of
// setSPISpeed(). The (SPIClass*, cs, dc, rst) constructor selects real
// hardware SPI; ESP32-C3's SPI peripheral still remaps to any GPIO via
// SPI.begin() in setup(), so the wiring is unchanged.
Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);

// ============================================================
// MPU6050 — 6-axis accel + gyro, I2C
// ============================================================
// SPI pins above (6/7/10/2/3) are already spoken for by the TFT, so I2C
// reuses GPIO8/GPIO9 -- same pins clock_weather/ uses for its SSD1306
// OLED, proven to boot cleanly despite GPIO8/9 being ESP32-C3 strapping
// pins (see hardware-and-tools SKILL.md).
#define MPU_SDA 8
#define MPU_SCL 9

Adafruit_MPU6050 mpu;
bool mpuOk = false;

// ============================================================
// Color palette (RGB565)
// ============================================================
#define COL_BG      0x0000  // black
#define COL_FG      0xFFFF  // white
#define COL_DIM     0x7BEF  // mid gray
#define COL_ACCENT  0x07FF  // cyan
#define COL_WARN    0x780F  // purple (error state)

// axis colors follow the common X=red/Y=green/Z=blue IMU convention
#define COL_AXIS_X  0xF800  // red
#define COL_AXIS_Y  0x07E0  // green
#define COL_AXIS_Z  0x5D9F  // blue

#define TICK_INTERVAL_MS 100
unsigned long lastTick = 0;
bool firstDraw = true;

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(TFT_W, TFT_H);
  tft.setSPISpeed(40000000);
  tft.setRotation(0);
  tft.fillScreen(COL_BG);

  Wire.begin(MPU_SDA, MPU_SCL);
  mpuOk = mpu.begin();
  if (mpuOk) {
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    Serial.println("MPU6050 OK");
  } else {
    Serial.println("MPU6050 not found -- check wiring (SDA=GPIO8, SCL=GPIO9)");
  }

  drawStatic();
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  unsigned long now = millis();

  if (firstDraw) {
    drawStatic();
    firstDraw = false;
  }

  if (now - lastTick >= TICK_INTERVAL_MS) {
    drawBars();
    lastTick = now;
  }

  delay(10);
}

// ============================================================
// DRAWING
// ============================================================
// The much larger 240x320 panel (vs. the 160x80 module this started on)
// means all 6 axes fit on screen at once, big, with room to spare --
// no need to page-cycle accel/gyro separately anymore.
#define ROW_X0   45
#define ROW_X1   180
#define ROW_BARH 26
const int accelY[3] = {84, 120, 156};
const int gyroY[3]  = {214, 250, 286};

// Static title/labels/dividers, drawn once. Bars redraw independently on
// every tick (see drawAxisBar), so this never needs to run again unless
// the MPU6050 state itself changes.
void drawStatic() {
  tft.fillScreen(COL_BG);

  tft.setTextColor(COL_ACCENT);
  tft.setTextSize(3);
  tft.setCursor(8, 8);
  tft.print("MPU6050");

  tft.setTextColor(COL_DIM);
  tft.setTextSize(1);
  tft.setCursor(8, 38);
  tft.print("6-axis accel + gyro, live");

  tft.drawFastHLine(8, 50, TFT_W - 16, COL_DIM);

  if (!mpuOk) {
    tft.setTextColor(COL_WARN);
    tft.setTextSize(2);
    tft.setCursor(20, 140);
    tft.print("MPU6050 not found");
    tft.setTextColor(COL_DIM);
    tft.setTextSize(1);
    tft.setCursor(20, 168);
    tft.print("check wiring: SDA=GPIO8 SCL=GPIO9");
    return;
  }

  tft.setTextColor(COL_FG);
  tft.setTextSize(2);
  tft.setCursor(8, 58);
  tft.print("ACCEL (m/s^2)");

  tft.setCursor(8, 192);
  tft.print("GYRO (deg/s)");
}

// One persisted bar "extent" per row (signed pixel length from the
// midline: positive = grown right, negative = grown left), in the same
// aX/aY/aZ/gX/gY/gZ order drawBars() draws in. Lets drawAxisBar touch only
// the pixels that actually changed instead of blanking the whole track.
int prevBarLen[6] = {0, 0, 0, 0, 0, 0};

// A single bidirectional bar centered on the track's midpoint -- fills
// right for positive values, left for negative, clamped to +/-maxVal.
// Only the delta between the previous and new extent is touched (grown
// sliver painted in color, shrunk sliver painted back to background), so
// a near-static reading doesn't blank-and-refill the whole bar every
// tick -- that full-track clear was the visible "refreshing" flicker.
void drawAxisBar(int y, const char* label, float value, float maxVal, uint16_t color, int &prevLen) {
  int mid = (ROW_X0 + ROW_X1) / 2;
  int halfW = (ROW_X1 - ROW_X0) / 2;

  tft.setTextSize(3);
  tft.setTextColor(COL_FG, COL_BG);
  tft.setCursor(4, y + 1);
  tft.print(label);
  tft.drawFastVLine(mid, y, ROW_BARH, COL_DIM);

  float clamped = constrain(value, -maxVal, maxVal);
  int newAbs = (int)((fabs(clamped) / maxVal) * halfW);
  int newLen = (clamped >= 0) ? newAbs : -newAbs;

  if (newLen != prevLen) {
    bool newPos = newLen >= 0, oldPos = prevLen >= 0;
    int oldAbs = abs(prevLen);

    if (newPos == oldPos) {
      if (newAbs > oldAbs) {
        int from = oldAbs, to = newAbs;
        tft.fillRect(newPos ? mid + from : mid - to, y, to - from, ROW_BARH, color);
      } else if (newAbs < oldAbs) {
        int from = newAbs, to = oldAbs;
        tft.fillRect(oldPos ? mid + from : mid - to, y, to - from, ROW_BARH, COL_BG);
      }
    } else {
      // crossed zero -- clear the old side, paint the new side
      if (oldAbs > 0) tft.fillRect(oldPos ? mid : mid - oldAbs, y, oldAbs, ROW_BARH, COL_BG);
      if (newAbs > 0) tft.fillRect(newPos ? mid : mid - newAbs, y, newAbs, ROW_BARH, color);
    }
    prevLen = newLen;
  }

  char valBuf[8];
  snprintf(valBuf, sizeof(valBuf), "%.0f", value);
  tft.setTextSize(2);
  tft.setTextColor(COL_DIM, COL_BG);
  tft.setCursor(ROW_X1 + 8, y + 5);
  tft.print(valBuf);
}

void drawBars() {
  if (!mpuOk) return;

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  float gx = g.gyro.x * 180.0 / PI, gy = g.gyro.y * 180.0 / PI, gz = g.gyro.z * 180.0 / PI;

  drawAxisBar(accelY[0], "X", a.acceleration.x, 20.0, COL_AXIS_X, prevBarLen[0]);
  drawAxisBar(accelY[1], "Y", a.acceleration.y, 20.0, COL_AXIS_Y, prevBarLen[1]);
  drawAxisBar(accelY[2], "Z", a.acceleration.z, 20.0, COL_AXIS_Z, prevBarLen[2]);

  drawAxisBar(gyroY[0], "X", gx, 250.0, COL_AXIS_X, prevBarLen[3]);
  drawAxisBar(gyroY[1], "Y", gy, 250.0, COL_AXIS_Y, prevBarLen[4]);
  drawAxisBar(gyroY[2], "Z", gz, 250.0, COL_AXIS_Z, prevBarLen[5]);

  Serial.printf("accel[m/s^2] x=%7.2f y=%7.2f z=%7.2f   gyro[deg/s] x=%7.1f y=%7.1f z=%7.1f\n",
                a.acceleration.x, a.acceleration.y, a.acceleration.z, gx, gy, gz);
}
