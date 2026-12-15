// Battery fuel gauge support for the Adafruit Feather ESP32-S2/S3 (MAX17048 on newer boards,
// LC709203F on older ones), plus a RAM history of readings and USB connection state.
//
// The LC709203F is read with raw I2C rather than Adafruit's library: the library's
// begin() makes a write the chip rejects, and on this ESP32 core every I2C transaction
// after that failure fails too. Plain register reads are reliable.

#pragma once

#include <Wire.h>
#include <USB.h>
#include <Adafruit_MAX1704X.h>

const int HISTORY_LEN = 720;  // 12 hours at one reading per minute

struct Reading {
  uint32_t seconds;  // since boot
  float volts;
  float percent;
  float rate;  // %/hr, MAX17048 only (NAN otherwise)
  bool usb;
};

enum Gauge { GAUGE_NONE, GAUGE_MAX17048, GAUGE_LC709203F };
Gauge gauge = GAUGE_NONE;
Adafruit_MAX17048 max17048;

// ---- LC709203F raw access ----

const uint8_t LC_ADDR = 0x0B;
const uint8_t LC_REG_APA = 0x0B;      // battery size adjustment
const uint8_t LC_REG_VOLTAGE = 0x09;  // mV
const uint8_t LC_REG_ITE = 0x0F;      // charge, 0.1% units
const uint8_t LC_REG_PROFILE = 0x12;  // 1 = 4.2V LiPo
const uint8_t LC_REG_VERSION = 0x11;
const uint8_t LC_REG_POWER_MODE = 0x15;  // 1 = operational, 2 = sleep
const uint16_t LC_POWER_OPERATE = 1;
const uint16_t LC_APA_500MAH = 0x10;

uint8_t crc8(const uint8_t *data, int len) {
  uint8_t crc = 0;
  for (int i = 0; i < len; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) crc = crc & 0x80 ? (crc << 1) ^ 0x07 : crc << 1;
  }
  return crc;
}

bool lcRead(uint8_t reg, uint16_t &out) {
  Wire.beginTransmission(LC_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(LC_ADDR, (uint8_t)3) != 3) return false;
  uint8_t lo = Wire.read(), hi = Wire.read(), crc = Wire.read();
  uint8_t msg[] = {(uint8_t)(LC_ADDR << 1), reg, (uint8_t)(LC_ADDR << 1 | 1), lo, hi};
  if (crc8(msg, 5) != crc) return false;
  out = (hi << 8) | lo;
  return true;
}

bool lcWrite(uint8_t reg, uint16_t value) {
  uint8_t msg[] = {(uint8_t)(LC_ADDR << 1), reg, (uint8_t)(value & 0xFF), (uint8_t)(value >> 8)};
  Wire.beginTransmission(LC_ADDR);
  Wire.write(reg);
  Wire.write(msg[2]);
  Wire.write(msg[3]);
  Wire.write(crc8(msg, 4));
  bool ok = Wire.endTransmission() == 0;
  if (!ok) {  // recover the driver after a failed transaction
    Wire.end();
    Wire.begin();
  }
  return ok;
}

// Puts the chip in operational mode (it stops measuring in sleep mode) and sets the
// battery parameters. Needed at startup and again whenever the chip has been reset,
// e.g. by the battery being unplugged and plugged back in (the chip runs off VBAT).
void lcConfigure() {
  if (!lcWrite(LC_REG_POWER_MODE, LC_POWER_OPERATE)) Serial.println("LC709203F: power mode write rejected");
  // Accuracy tuning; readings still work if these are rejected.
  if (!lcWrite(LC_REG_APA, LC_APA_500MAH)) Serial.println("LC709203F: pack size write rejected");
  if (!lcWrite(LC_REG_PROFILE, 1)) Serial.println("LC709203F: profile write rejected");
}

bool lcBegin() {
  uint16_t version;
  // The chip sleeps and may ignore the first transaction, which wakes it.
  if (!lcRead(LC_REG_VERSION, version) && !lcRead(LC_REG_VERSION, version)) return false;
  lcConfigure();
  return true;
}

Reading history[HISTORY_LEN];
int historyCount = 0;  // total recorded; ring index is historyCount % HISTORY_LEN

// USB has no VBUS sense pin on this board; unplugging shows up as a bus suspend.
volatile bool usbConnected = false;

void onUsbEvent(void *, esp_event_base_t, int32_t id, void *) {
  if (id == ARDUINO_USB_STARTED_EVENT || id == ARDUINO_USB_RESUME_EVENT) usbConnected = true;
  if (id == ARDUINO_USB_STOPPED_EVENT || id == ARDUINO_USB_SUSPEND_EVENT) usbConnected = false;
}

void enableI2CPower() {
  // GPIO 7 switches I2C power, with opposite polarity on different board revisions;
  // its resting level is "off", so drive the opposite.
  pinMode(PIN_I2C_POWER, INPUT);
  delay(1);
  bool rest = digitalRead(PIN_I2C_POWER);
  pinMode(PIN_I2C_POWER, OUTPUT);
  digitalWrite(PIN_I2C_POWER, !rest);
  delay(10);
}

// Registers for USB events and powers the fuel gauge. Call before Serial.begin().
void beginBattery() {
  USB.onEvent(onUsbEvent);
  usbConnected = (bool)USB;  // USB may already be up (CDC on boot) before events are hooked
  enableI2CPower();
}

void updateUsb() {}  // usbConnected is kept current by onUsbEvent

// Called until a gauge is found: it only answers when a battery is attached.
void detectGauge() {
  Wire.begin();
  if (lcBegin()) {
    gauge = GAUGE_LC709203F;
    Serial.println("found LC709203F fuel gauge");
  } else if (max17048.begin()) {
    gauge = GAUGE_MAX17048;
    Serial.println("found MAX17048 fuel gauge");
  }
}

bool readBattery(Reading &r) {
  if (gauge == GAUGE_NONE) detectGauge();
  r.seconds = millis() / 1000;
  r.usb = usbConnected;
  switch (gauge) {
    case GAUGE_MAX17048:
      r.volts = max17048.cellVoltage();
      r.percent = max17048.cellPercent();
      r.rate = max17048.chargeRate();
      return true;
    case GAUGE_LC709203F: {
      uint16_t mode, mv, ite;
      if (lcRead(LC_REG_POWER_MODE, mode) && mode != LC_POWER_OPERATE) {
        Serial.printf("LC709203F: in power mode %u (was reset?), reconfiguring\n", mode);
        lcConfigure();
      }
      if (!lcRead(LC_REG_VOLTAGE, mv) || !lcRead(LC_REG_ITE, ite)) return false;
      r.volts = mv / 1000.0;
      r.percent = ite / 10.0;
      r.rate = NAN;
      return true;
    }
    default:
      return false;
  }
}

const char *batteryStatus(const Reading &r) {
  if (isnan(r.rate)) return r.usb ? "on USB" : "on battery";  // LC709203F: no rate
  return r.rate > 0.5 ? "charging" : r.rate < -0.5 ? "discharging" : "idle/full";
}

void printReading(const Reading &r) {
  Serial.printf("t=%lus %.3fV %.1f%% ", (unsigned long)r.seconds, r.volts, r.percent);
  if (!isnan(r.rate)) Serial.printf("%+.1f%%/hr ", r.rate);
  Serial.printf("%s, usb %s\n", batteryStatus(r), r.usb ? "connected" : "disconnected");
}

void recordReading(const Reading &r) {
  history[historyCount % HISTORY_LEN] = r;
  historyCount++;
}

void printHistory() {
  int n = min(historyCount, HISTORY_LEN);
  Serial.printf("# %d readings\n", n);
  Serial.println("seconds,volts,percent,rate_pct_per_hr,usb");
  for (int i = historyCount - n; i < historyCount; i++) {
    const Reading &r = history[i % HISTORY_LEN];
    Serial.printf("%lu,%.3f,%.1f,%.1f,%d\n", (unsigned long)r.seconds, r.volts, r.percent,
                  r.rate, r.usb);
  }
}
