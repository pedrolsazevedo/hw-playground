/* Tamaguino DevKitV1 hardware bring-up test
   Same pins as tamaguino_st7789v.ino's DevKitV1 build (see that
   sketch's own header comment / wiring_esp32_devkitv1.png) -- this
   deliberately skips Tamaguino's GFXcanvas16 + 2x-upscale rendering
   path entirely, writing straight to the real screen instead. If the
   display works cleanly here but shows static/garbage in the full
   game, that points at the canvas/upscale code; if it's still garbled
   here too, that points at the wiring/SPI itself.

   Press B1 to cycle setRotation() 0->1->2->3->0... so you can find the
   orientation that matches how the panel is physically mounted --
   logged both on-screen (top-left) and over Serial (115200).

   6 buttons total -- B1/B2/B3 are the original menu-nav buttons,
   B4/B5/B6 are tamaguino_classic's feed/play/discipline hotkeys (this
   tool doesn't trigger any actions for them, just confirms they read
   correctly).

   Prints live MPU6050 readings and all 6 button states both on-screen
   and over Serial.
*/

#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// TFT -- same pins as tamaguino_st7789v.ino's DevKitV1 build
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS   5
#define TFT_DC   17
#define TFT_RST  16
Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);

// Buttons -- same pins, INPUT_PULLUP, active-LOW
#define BUTTON1_PIN 32
#define BUTTON2_PIN 33
#define BUTTON3_PIN 25
// Hotkeys -- same pins as tamaguino_classic's feed/play/discipline
// shortcuts (see that project's wiring_hotkeys.png)
#define BUTTON4_PIN 27
#define BUTTON5_PIN 14
#define BUTTON6_PIN 4

// MPU6050 -- same pins
#define MPU_SDA 21
#define MPU_SCL 22
Adafruit_MPU6050 mpu;
bool mpuOk = false;

#define COL_BG     0x0000
#define COL_FG     0xFFFF
#define COL_DIM    0x7BEF
#define COL_ACCENT 0x07FF
#define COL_GOOD   0x07E0
#define COL_WARN   0xF800

int rotation = 1;   // starting guess -- press B1 to cycle and compare
int w, h;            // tft.width()/height(), refreshed on every rotation change

// Redraws the whole static layout using the CURRENT tft.width()/height(),
// so it stays readable across all 4 rotations instead of relying on
// hardcoded landscape-only pixel positions (which is what clipped the
// B3 label earlier).
void drawStaticLayout() {
  w = tft.width();
  h = tft.height();
  tft.fillScreen(COL_BG);

  tft.setTextSize(2);
  tft.setTextColor(COL_ACCENT);
  tft.setCursor(10, 10);
  tft.printf("ROT %d  (%dx%d)", rotation, w, h);

  tft.setTextColor(mpuOk ? COL_GOOD : COL_WARN);
  tft.setCursor(10, 34);
  tft.print(mpuOk ? "MPU6050: OK" : "MPU6050: NOT FOUND");

  tft.setTextColor(COL_DIM);
  tft.setCursor(10, 60);
  tft.print("ACCEL m/s^2");
  tft.setCursor(w / 2 + 10, 60);
  tft.print("GYRO deg/s");

  tft.drawFastHLine(10, h - 58, w - 20, COL_DIM);
  tft.setCursor(10, h - 48);
  tft.print("B1=rotate  B2/3/4/5/6=test");
}

void logRotation() {
  Serial.printf("Rotation -> %d (%dx%d)\n", rotation, w, h);
}

void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(BUTTON1_PIN, INPUT_PULLUP);
  pinMode(BUTTON2_PIN, INPUT_PULLUP);
  pinMode(BUTTON3_PIN, INPUT_PULLUP);
  pinMode(BUTTON4_PIN, INPUT_PULLUP);
  pinMode(BUTTON5_PIN, INPUT_PULLUP);
  pinMode(BUTTON6_PIN, INPUT_PULLUP);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  // init() takes the panel's NATIVE portrait resolution (240x320), not
  // the already-rotated landscape size -- every other working ST7789V
  // project in this repo follows this order. Passing the rotated size
  // here was the actual bug: it made the driver miscalculate its GRAM
  // column addressing, producing static in the two edge lanes that
  // exactly line up with the swapped width/height.
  tft.init(240, 320);
  tft.setSPISpeed(10000000);
  tft.setRotation(rotation);

  Wire.begin(MPU_SDA, MPU_SCL);
  mpuOk = mpu.begin();
  if (mpuOk) {
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }
  Serial.println(mpuOk ? "MPU6050 OK" : "MPU6050 not found (SDA=GPIO21, SCL=GPIO22)");

  drawStaticLayout();
  logRotation();
}

unsigned long lastUpdate = 0;
bool b1Prev = false;

void loop() {
  if (millis() - lastUpdate < 150) return;
  lastUpdate = millis();

  bool b1 = digitalRead(BUTTON1_PIN) == LOW;
  bool b2 = digitalRead(BUTTON2_PIN) == LOW;
  bool b3 = digitalRead(BUTTON3_PIN) == LOW;
  bool b4 = digitalRead(BUTTON4_PIN) == LOW;
  bool b5 = digitalRead(BUTTON5_PIN) == LOW;
  bool b6 = digitalRead(BUTTON6_PIN) == LOW;

  // Edge-triggered so one press = one rotation step, not one step per
  // 150ms tick the button stays held down.
  if (b1 && !b1Prev) {
    rotation = (rotation + 1) % 4;
    tft.setRotation(rotation);
    drawStaticLayout();
    logRotation();
  }
  b1Prev = b1;

  tft.setTextSize(2);
  tft.setCursor(10, h - 38);
  tft.setTextColor(b1 ? COL_GOOD : COL_DIM, COL_BG);
  tft.print("B1");
  tft.setCursor(w / 3 + 10, h - 38);
  tft.setTextColor(b2 ? COL_GOOD : COL_DIM, COL_BG);
  tft.print("B2");
  tft.setCursor(2 * w / 3 + 10, h - 38);
  tft.setTextColor(b3 ? COL_GOOD : COL_DIM, COL_BG);
  tft.print("B3");

  tft.setCursor(10, h - 20);
  tft.setTextColor(b4 ? COL_GOOD : COL_DIM, COL_BG);
  tft.print("B4");
  tft.setCursor(w / 3 + 10, h - 20);
  tft.setTextColor(b5 ? COL_GOOD : COL_DIM, COL_BG);
  tft.print("B5");
  tft.setCursor(2 * w / 3 + 10, h - 20);
  tft.setTextColor(b6 ? COL_GOOD : COL_DIM, COL_BG);
  tft.print("B6");

  if (mpuOk) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    float gx = g.gyro.x * 180.0 / PI, gy = g.gyro.y * 180.0 / PI, gz = g.gyro.z * 180.0 / PI;

    char buf[16];
    tft.setTextColor(COL_FG, COL_BG);

    snprintf(buf, sizeof(buf), "X%7.2f", a.acceleration.x);
    tft.setCursor(10, 85); tft.print(buf);
    snprintf(buf, sizeof(buf), "Y%7.2f", a.acceleration.y);
    tft.setCursor(10, 110); tft.print(buf);
    snprintf(buf, sizeof(buf), "Z%7.2f", a.acceleration.z);
    tft.setCursor(10, 135); tft.print(buf);

    snprintf(buf, sizeof(buf), "X%7.1f", gx);
    tft.setCursor(w / 2 + 10, 85); tft.print(buf);
    snprintf(buf, sizeof(buf), "Y%7.1f", gy);
    tft.setCursor(w / 2 + 10, 110); tft.print(buf);
    snprintf(buf, sizeof(buf), "Z%7.1f", gz);
    tft.setCursor(w / 2 + 10, 135); tft.print(buf);

    Serial.printf("accel x=%.2f y=%.2f z=%.2f  gyro x=%.1f y=%.1f z=%.1f  btn1=%d btn2=%d btn3=%d btn4=%d btn5=%d btn6=%d\n",
                  a.acceleration.x, a.acceleration.y, a.acceleration.z, gx, gy, gz, b1, b2, b3, b4, b5, b6);
  } else {
    Serial.printf("btn1=%d btn2=%d btn3=%d btn4=%d btn5=%d btn6=%d\n", b1, b2, b3, b4, b5, b6);
  }
}
