// m4-teddy-tree: Feather M4 Express with a 130-LED Christmas string on a 5A wall adapter,
// in a kid's room. Keep REMEMBER_PATTERN on here: he wants his pattern back after a
// power-down.
// Flash: ./flash.sh m4-teddy-tree. Every setting and its default: lib/Lights/src/LightsConfig.h.

#define DEVICE_NAME "m4-teddy-tree"
#define LIGHTS_BOARD FEATHER_M4  // flash.sh reads this to pick the compiler target and upload method

// Strip
#define STRIP_DATA_PIN 12
#define STRIP_LEDS 130  // until calibrated
#define STRIP_MILLIAMPS 5000  // the 5A adapter powers the strip directly

// Button from pin 6 to 3V: short press = next pattern, hold 1s and release = resume
// rotating, hold 3s = calibrate the LED count.
#define NEXT_BUTTON_PIN 6

// Battery: VBAT divider on A6 (the default). The strip isn't on the battery, and with no
// battery attached VBAT reads the charger's noisy output, so no low-battery cutoff.
#define STRIP_BATTERY_CUTOFF 0

#include <Lights.h>

void setup() { lightsSetup(); }
void loop() { lightsLoop(); }
