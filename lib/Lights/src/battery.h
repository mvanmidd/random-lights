// Battery readings (backend chosen by BATTERY_MONITOR), a RAM history, and printing.
// Each backend provides beginBatteryBackend() and readBatteryBackend(Reading &), which
// fills in volts, percent and (fuel gauge only) rate.

#pragma once

const int HISTORY_LEN = 720;  // 12 hours at one reading per minute

struct Reading {
  uint32_t seconds;  // since boot
  float volts;
  float percent;
  float rate;  // %/hr; MAX17048 fuel gauge only (NAN otherwise)
  bool usb;
};

#if BATTERY_MONITOR == BATTERY_VBAT
#include "battery_vbat.h"
#elif BATTERY_MONITOR == BATTERY_GAUGE
#include "battery_gauge.h"
#else
void beginBatteryBackend() {}
bool readBatteryBackend(Reading &) { return false; }
#endif

void beginBattery() {
  beginBatteryBackend();
}

// False if there's no reading (no battery monitor, or no fuel gauge found).
bool readBattery(Reading &r) {
  r.seconds = millis() / 1000;
  r.usb = usbConnected;
  r.rate = NAN;
  return readBatteryBackend(r);
}

// (The SAMD core's printf can't format floats, so these use print().)
void printReading(const Reading &r) {
  Serial.print("t=");
  Serial.print(r.seconds);
  Serial.print("s ");
  Serial.print(r.volts, 3);
  Serial.print(BATTERY_MONITOR == BATTERY_VBAT ? "V ~" : "V ");  // VBAT percent is a rough estimate
  Serial.print(r.percent, BATTERY_MONITOR == BATTERY_VBAT ? 0 : 1);
  Serial.print("% ");
  if (!isnan(r.rate)) {
    if (r.rate >= 0) Serial.print('+');
    Serial.print(r.rate, 1);
    Serial.print("%/hr ");
    Serial.print(r.rate > 0.5 ? "charging, " : r.rate < -0.5 ? "discharging, " : "idle/full, ");
  }
  Serial.println(r.usb ? "on USB" : "on battery");
}

Reading history[HISTORY_LEN];
int historyCount = 0;  // total recorded; ring index is historyCount % HISTORY_LEN

void recordReading(const Reading &r) {
  history[historyCount % HISTORY_LEN] = r;
  historyCount++;
}

void printHistory() {
  int n = historyCount < HISTORY_LEN ? historyCount : HISTORY_LEN;
  Serial.print("# ");
  Serial.print(n);
  Serial.println(" readings");
  Serial.println("seconds,volts,percent,rate_pct_per_hr,usb");
  for (int i = historyCount - n; i < historyCount; i++) {
    const Reading &r = history[i % HISTORY_LEN];
    Serial.print(r.seconds);
    Serial.print(',');
    Serial.print(r.volts, 3);
    Serial.print(',');
    Serial.print(r.percent, 1);
    Serial.print(',');
    Serial.print(r.rate, 1);
    Serial.print(',');
    Serial.println(r.usb);
  }
}
