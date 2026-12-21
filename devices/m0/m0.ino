// m0: Feather M0 Basic Proto with a 100-LED Christmas string, in a battery box (2000mAh LiPo).
// Flash: ./flash.sh m0. Every setting and its default: lib/Lights/src/LightsConfig.h.

#define DEVICE_NAME "m0"
#define LIGHTS_BOARD FEATHER_M0  // flash.sh reads this to pick the compiler target and upload method

// Strip, powered from BAT (the LiPo, or the charger while on USB). 3.3V data is fine at
// that voltage.
#define STRIP_DATA_PIN 12
#define STRIP_LEDS 100  // measured with calibration, 2026-12-20
#define STRIP_MILLIAMPS 1000  // 2000mAh battery: about 2 hours at the full limit

// Button from pin 6 to 3V: short press = next pattern, hold 1s and release = resume
// rotating, hold 3s = calibrate the LED count.
#define NEXT_BUTTON_PIN 6

// Battery: VBAT divider on A7 = pin 9 (the default; keep pin 9 free). The strip runs from
// the battery, so the low-battery cutoff stays on (the default).

#include <Lights.h>

void setup() { lightsSetup(); }
void loop() { lightsLoop(); }
