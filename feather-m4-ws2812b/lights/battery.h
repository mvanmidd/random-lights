// Battery monitoring for the Adafruit Feather M4 Express: LiPo voltage from the onboard
// VBAT divider, a rough charge estimate, USB connection state, and a RAM history.
// (Copied from the Feather M0 version; only the VBAT pin differs.)
//
// The board has no fuel gauge. VBAT goes through a 100k/100k divider to A6 (an internal
// pin on this board, so it doesn't use up a header pin). Percent is estimated from a
// typical LiPo discharge curve, so treat it as a guide: under LED load the voltage
// sags and the estimate reads low; on USB the charger holds it near 4.2V and it reads
// near 100% while charging. With no battery attached, VBAT shows the charger's output
// (~4.2V, noisy), which looks like a full battery.

#pragma once

#include <Arduino.h>

const int VBAT_PIN = A6;
const int HISTORY_LEN = 720;  // 12 hours at one reading per minute (~11.5KB of RAM)

struct Reading {
  uint32_t seconds;  // since boot
  float volts;
  float percent;
  bool usb;
};

// ---- USB connection ----

// There's no VBUS sense pin. Instead: while the board is attached to an active host,
// the host sends a start-of-frame every 1ms and the USB peripheral's frame number
// counts up. If it stops changing, USB is unplugged (or the host is asleep).
const unsigned long USB_IDLE_MS = 50;
bool usbConnected = false;

void updateUsb() {
  static uint16_t lastFrame = 0;
  static unsigned long lastChange = 0;
  uint16_t frame = USB->DEVICE.FNUM.bit.FNUM;
  if (frame != lastFrame) {
    lastFrame = frame;
    lastChange = millis();
  }
  usbConnected = lastChange != 0 && millis() - lastChange < USB_IDLE_MS;
}

// ---- Voltage and charge ----

float readVbat() {
  const int SAMPLES = 16;
  uint32_t sum = 0;
  for (int i = 0; i < SAMPLES; i++) sum += analogRead(VBAT_PIN);
  return sum / (float)SAMPLES * 2 * 3.3 / 4096;  // 12-bit ADC, 3.3V reference, /2 divider
}

// Typical single-cell LiPo resting voltage vs charge.
const float CURVE_V[] = {3.27, 3.61, 3.69, 3.71, 3.73, 3.75, 3.77, 3.79, 3.80, 3.82, 3.84,
                         3.85, 3.87, 3.91, 3.95, 3.98, 4.02, 4.08, 4.11, 4.15, 4.20};
const int CURVE_LEN = sizeof(CURVE_V) / sizeof(CURVE_V[0]);  // 0%, 5%, ... 100%

float voltsToPercent(float v) {
  if (v <= CURVE_V[0]) return 0;
  if (v >= CURVE_V[CURVE_LEN - 1]) return 100;
  int i = 1;
  while (v > CURVE_V[i]) i++;
  float frac = (v - CURVE_V[i - 1]) / (CURVE_V[i] - CURVE_V[i - 1]);
  return (i - 1 + frac) * 100.0 / (CURVE_LEN - 1);
}

void beginBattery() {
  analogReadResolution(12);
}

bool readBattery(Reading &r) {
  r.seconds = millis() / 1000;
  r.usb = usbConnected;
  r.volts = readVbat();
  r.percent = voltsToPercent(r.volts);
  return true;
}

// ---- Printing and history ----
// (This core's printf can't format floats, so these use print().)

void printReading(const Reading &r) {
  Serial.print("t=");
  Serial.print(r.seconds);
  Serial.print("s ");
  Serial.print(r.volts, 3);
  Serial.print("V ~");
  Serial.print(r.percent, 0);
  Serial.print("% ");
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
  Serial.println("seconds,volts,percent,usb");
  for (int i = historyCount - n; i < historyCount; i++) {
    const Reading &r = history[i % HISTORY_LEN];
    Serial.print(r.seconds);
    Serial.print(',');
    Serial.print(r.volts, 3);
    Serial.print(',');
    Serial.print(r.percent, 1);
    Serial.print(',');
    Serial.println(r.usb);
  }
}
