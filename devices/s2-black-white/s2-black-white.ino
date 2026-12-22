// s2-black-white: Feather ESP32-S2 (black/white headers) with two strip outputs, on a 5A
// wall adapter. No battery in use; its STEMMA QT connector was removed.
// Flash: ./flash.sh s2-black-white. Every setting and its default: lib/Lights/src/LightsConfig.h.

#define DEVICE_NAME "s2-black-white"
#define LIGHTS_BOARD FEATHER_ESP32S2  // flash.sh reads this to pick the compiler target and upload method

#define STRIP_COUNT 2
#define STRIP_MILLIAMPS 5000  // 5A wall adapter, shared by both strips

// Strip 1: the Adafruit 6026 pebble strand, 100 LEDs.
#define STRIP_DATA_PIN 12
#define STRIP_LEDS 100  // until calibrated
#define STRIP_COLOR_ORDER NEO_BGR  // this strand is BGR (found with tools/colororder). The board's
                                   // sacrificial pixel (GRB) shows wrong colors; it only relays data.
#define NEXT_BUTTON_PIN 6

// Strip 2: a sacrificial pixel, then four 12-LED rings, all standard WS2812B (GRB). Data on
// pin 11 and button on pin 5 (the defaults: one below strip 1's). Runs the ring patterns;
// the sacrificial pixel shows the rings' average color while they run.
#define STRIP2_LEDS 49  // 1 + 4 x 12
#define STRIP2_COLOR_ORDER NEO_GRB
#define STRIP2_PATTERN_SET PATTERNS_RINGS
#define STRIP2_RING_LEDS 12
#define STRIP2_RING_START 1  // skip the sacrificial pixel

// Buttons from their pin to 3V: short press = next pattern, hold 1s and release = resume
// rotating, hold 3s = calibrate that strip's LED count.

// Battery: the onboard MAX17048 fuel gauge (the default for this board). The strips aren't
// on the battery, so no low-battery cutoff; with no battery the gauge reads the charger.
#define STRIP_BATTERY_CUTOFF 0

#include <Lights.h>

void setup() { lightsSetup(); }
void loop() { lightsLoop(); }
