// m0: Feather M0 Basic Proto in a battery box (2000mAh LiPo), driving a sacrificial pixel
// and four 12-LED rings (until 2026-12-22: a 100-LED Christmas string).
// Flash: ./flash.sh m0. Every setting and its default: lib/Lights/src/LightsConfig.h.

#define DEVICE_NAME "m0"
#define LIGHTS_BOARD FEATHER_M0  // flash.sh reads this to pick the compiler target and upload method

// Strip, powered from BAT (the LiPo, or the charger while on USB). 3.3V data is fine at
// that voltage.
#define STRIP_DATA_PIN 12
#define STRIP_LEDS 49  // 1 sacrificial pixel + 4 x 12
#define STRIP_MILLIAMPS 1000  // 2000mAh battery: about 2 hours at the full limit
#define STRIP_COLOR_ORDER NEO_GRB
#define STRIP_PATTERN_SET PATTERNS_RINGS
#define STRIP_RING_LEDS 12
#define STRIP_RING_START 1  // skip the sacrificial pixel; it shows the rings' average color

// Button from pin 6 to 3V: short press = next pattern, hold 1s and release = resume
// rotating, hold 3s = calibrate the LED count.
#define NEXT_BUTTON_PIN 6

// Battery: VBAT divider on A7 = pin 9 (the default; keep pin 9 free). The strip runs from
// the battery, so the low-battery cutoff stays on (the default).

#include <Lights.h>

void setup() { lightsSetup(); }
void loop() { lightsLoop(); }
