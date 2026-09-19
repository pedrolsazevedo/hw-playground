// Minimal I2C bus scanner to diagnose a hanging Wire.begin()/device.begin() elsewhere.
// Prints heartbeats so a hang is visible as "stuck after X" rather than total silence.
#include <Wire.h>

#define SDA_PIN 8
#define SCL_PIN 9

void setup() {
  Serial.begin(115200);
  delay(2000); // give native USB CDC time to enumerate before we print anything
  Serial.println("I2C scanner starting...");

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setTimeOut(200); // ms; avoid indefinite hang if bus is stuck
  Serial.println("Wire.begin() returned, bus initialized.");
}

void loop() {
  Serial.println("Scanning I2C bus (addresses 1-126)...");
  int found = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    byte err = Wire.endTransmission();
    if (err == 0) {
      Serial.printf("  Found device at 0x%02X\n", addr);
      found++;
    }
  }
  if (found == 0) {
    Serial.println("  No devices found.");
  }
  Serial.println("Scan complete.\n");
  delay(3000);
}
