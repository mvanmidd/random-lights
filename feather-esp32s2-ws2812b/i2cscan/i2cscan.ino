// I2C diagnostic: reports GPIO 7's resting level, then scans the I2C bus with the
// I2C power switch driven LOW and HIGH. Send any character to rerun.

#include <Wire.h>

void scan(int level) {
  pinMode(PIN_I2C_POWER, OUTPUT);
  digitalWrite(PIN_I2C_POWER, level);
  delay(50);
  Wire.begin();
  Serial.printf("I2C power pin %s:", level ? "HIGH" : "LOW");
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf(" 0x%02X", addr);
      found++;
    }
  }
  Serial.println(found ? "" : " nothing");
  Wire.end();
}

void run() {
  pinMode(PIN_I2C_POWER, INPUT);
  delay(5);
  Serial.printf("GPIO 7 resting level: %s\n", digitalRead(PIN_I2C_POWER) ? "HIGH" : "LOW");
  scan(LOW);
  scan(HIGH);
}

void setup() {
  Serial.begin(115200);
}

void loop() {
  static unsigned long last = 0;
  if (millis() - last > 5000) {
    last = millis();
    run();
  }
  while (Serial.available()) Serial.read();
}
