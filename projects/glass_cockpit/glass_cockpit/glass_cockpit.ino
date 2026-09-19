// ============================================================
// Glass Cockpit — ESP32 + MPU6050 + GC9A01 Round Display
// ============================================================
// Libraries needed (install via Arduino IDE Library Manager):
//   - TFT_eSPI by Bodmer
//   - MPU6050 by Electronic Cats
//
// Display config: edit User_Setups/Setup200_GC9A01.h
// in your TFT_eSPI library folder (see tft_espi_config.h)
// ============================================================

#include <Wire.h>
#include <MPU6050.h>
#include <TFT_eSPI.h>
#include <SPI.h>

// ============================================================
// DISPLAY CONFIG — change only this block to switch displays
// ============================================================
#define DISPLAY_ROUND    // Comment out for square display
// #define DISPLAY_SQUARE

#ifdef DISPLAY_ROUND
  #define SCREEN_W   240
  #define SCREEN_H   240
  #define CENTER_X   120
  #define CENTER_Y   120
  #define RADIUS     120
  #define IS_ROUND   true
#else
  #define SCREEN_W   320
  #define SCREEN_H   240
  #define CENTER_X   160
  #define CENTER_Y   120
  #define RADIUS     120
  #define IS_ROUND   false
#endif

// Backlight pin (connect BL pin of display here for PWM dimming)
#define TFT_BL_PIN 21

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite canvas = TFT_eSprite(&tft);
MPU6050 mpu;

float filteredPitch = 0, filteredRoll = 0;
const float ALPHA = 0.95;
unsigned long lastTime = 0;

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  Wire.begin();

  // Init MPU6050
  mpu.initialize();
  if (!mpu.testConnection()) {
    Serial.println("MPU6050 not found! Check wiring.");
    while (1);
  }
  mpu.setDLPFMode(MPU6050_DLPF_BW_5); // Low-pass: filters car engine vibration

  // Init TFT
  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);

  // Backlight PWM (day/night dimming)
  ledcSetup(0, 5000, 8);
  ledcAttachPin(TFT_BL_PIN, 0);
  ledcWrite(0, 200); // 0=off, 255=max brightness

  // Sprite as full framebuffer — eliminates flicker
  canvas.createSprite(SCREEN_W, SCREEN_H);
  canvas.setColorDepth(16);

  lastTime = millis();
  Serial.println("Glass Cockpit Ready!");
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  int16_t ax, ay, az, gx, gy, gz;
  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

  float dt = (millis() - lastTime) / 1000.0f;
  lastTime = millis();

  // Accel angles
  float accelPitch = atan2(ay, az) * 180.0f / PI;
  float accelRoll  = atan2(-ax, az) * 180.0f / PI;

  // Gyro rates (°/s)
  float gyroPitch = gy / 131.0f;
  float gyroRoll  = gx / 131.0f;

  // Complementary filter: fast gyro + slow accel correction
  filteredPitch = ALPHA * (filteredPitch + gyroPitch * dt) + (1 - ALPHA) * accelPitch;
  filteredRoll  = ALPHA * (filteredRoll  + gyroRoll  * dt) + (1 - ALPHA) * accelRoll;

  drawFrame(filteredPitch, filteredRoll);

  delay(20); // ~50Hz
}

// ============================================================
// BRIGHTNESS CONTROL (call from loop if using light sensor)
// ============================================================
void setBrightness(uint8_t level) {
  ledcWrite(0, level); // 0–255
}

// ============================================================
// RENDERING
// ============================================================
void drawFrame(float pitch, float roll) {
  canvas.fillSprite(TFT_BLACK);

  renderHorizon(pitch, roll);
  drawBankIndicator(roll);
  drawPitchLadder(pitch);
  drawAircraftSymbol();
  drawHUD(pitch, roll);

  canvas.pushSprite(0, 0);
}

void renderHorizon(float pitch, float roll) {
  float rollRad = roll * PI / 180.0f;
  float sinR = sin(rollRad);
  float cosR = cos(rollRad);

  for (int x = 0; x < SCREEN_W; x++) {
    int dx = x - CENTER_X;
    int horizonY = CENTER_Y + (int)(dx * sinR + (pitch * 3.0f) * cosR);

    for (int y = 0; y < SCREEN_H; y++) {
      if (IS_ROUND) {
        int ddx = x - CENTER_X;
        int ddy = y - CENTER_Y;
        if ((ddx * ddx + ddy * ddy) > (RADIUS * RADIUS)) continue;
      }
      canvas.drawPixel(x, y, y < horizonY ? 0x02DF : 0x5200);
    }
  }

  // Horizon line
  for (int x = 0; x < SCREEN_W; x++) {
    int dx = x - CENTER_X;
    int hy = CENTER_Y + (int)(dx * sinR + (pitch * 3.0f) * cosR);
    for (int t = -2; t <= 2; t++) {
      int py = hy + t;
      if (IS_ROUND) {
        int ddx = x - CENTER_X;
        int ddy = py - CENTER_Y;
        if ((ddx * ddx + ddy * ddy) > (RADIUS * RADIUS)) continue;
      }
      if (py >= 0 && py < SCREEN_H)
        canvas.drawPixel(x, py, TFT_YELLOW);
    }
  }
}

void drawAircraftSymbol() {
  canvas.fillCircle(CENTER_X, CENTER_Y, 5, TFT_GREEN);
  canvas.fillRect(CENTER_X - 55, CENTER_Y - 3, 44, 6, TFT_GREEN);
  canvas.fillRect(CENTER_X + 11, CENTER_Y - 3, 44, 6, TFT_GREEN);
  canvas.fillRect(CENTER_X - 2, CENTER_Y - 18, 4, 14, TFT_GREEN);
}

void drawBankIndicator(float roll) {
  int bx = CENTER_X + (int)(roll * 1.2f);
  bx = constrain(bx, CENTER_X - 80, CENTER_X + 80);
  canvas.fillTriangle(bx, 12, bx - 7, 26, bx + 7, 26, TFT_WHITE);
  int marks[] = {-60, -30, -20, -10, 0, 10, 20, 30, 60};
  for (int b : marks) {
    int mx = CENTER_X + (int)(b * 1.2f);
    canvas.drawFastVLine(mx, 4, (b % 30 == 0) ? 14 : 8, TFT_WHITE);
  }
}

void drawPitchLadder(float pitch) {
  for (int deg = -30; deg <= 30; deg += 10) {
    if (deg == 0) continue;
    int y = CENTER_Y - (deg * 3) + (int)(pitch * 3);
    if (y < 30 || y > SCREEN_H - 30) continue;
    int lw = (abs(deg) <= 10) ? 30 : 50;
    canvas.drawFastHLine(CENTER_X - lw, y, lw - 5, TFT_WHITE);
    canvas.drawFastHLine(CENTER_X + 5,  y, lw - 5, TFT_WHITE);
    canvas.setTextColor(TFT_WHITE);
    canvas.setTextSize(1);
    canvas.setCursor(CENTER_X - lw - 16, y - 4);
    canvas.print(abs(deg));
  }
}

void drawHUD(float pitch, float roll) {
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextSize(1);
  canvas.setCursor(CENTER_X - 55, SCREEN_H - 25);
  canvas.printf("P: %+.1f", pitch);
  canvas.setCursor(CENTER_X + 10, SCREEN_H - 25);
  canvas.printf("R: %+.1f", roll);
  if (IS_ROUND) {
    canvas.drawCircle(CENTER_X, CENTER_Y, RADIUS - 1, TFT_DARKGREY);
    canvas.drawCircle(CENTER_X, CENTER_Y, RADIUS - 2, TFT_DARKGREY);
  }
}
