// Battery voltage from the Feather's onboard VBAT divider (M0: A7, M4: A6, HUZZAH32: A13), with a rough
// charge estimate. There's no fuel gauge, so percent comes from a typical LiPo discharge
// curve; treat it as a guide: under LED load the voltage sags and the estimate reads
// low; on USB the charger holds it near 4.2V and it reads near 100% while charging.
// With no battery attached, VBAT shows the charger's output (~4.2V, noisy), which looks
// like a full battery.

#pragma once

float readVbat() {
  const int SAMPLES = 16;
  uint32_t sum = 0;
#if defined(ARDUINO_ARCH_ESP32)
  // The ESP32's ADC isn't linear; the core corrects it with the chip's calibration.
  for (int i = 0; i < SAMPLES; i++) sum += analogReadMilliVolts(BATTERY_VBAT_PIN);
  return sum / (float)SAMPLES * 2 / 1000;  // /2 divider
#else
  for (int i = 0; i < SAMPLES; i++) sum += analogRead(BATTERY_VBAT_PIN);
  return sum / (float)SAMPLES * 2 * 3.3 / 4096;  // 12-bit ADC, 3.3V reference, /2 divider
#endif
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

void beginBatteryBackend() {
  analogReadResolution(12);
}

bool readBatteryBackend(Reading &r) {
  r.volts = readVbat();
  r.percent = voltsToPercent(r.volts);
  return true;
}
