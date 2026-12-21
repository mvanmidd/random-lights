// s2-black-white: Feather ESP32-S2 (black/white headers), 100-LED string on a 5A wall
// adapter. No battery in use; its STEMMA QT connector was removed.
// Flash: ./flash.sh s2-black-white. Every setting and its default: lib/Lights/src/LightsConfig.h.

#define DEVICE_NAME "s2-black-white"
#define LIGHTS_BOARD FEATHER_ESP32S2  // flash.sh reads this to pick the compiler target and upload method

// Strip
#define STRIP_DATA_PIN 12
#define STRIP_LEDS 100  // until calibrated
#define STRIP_MILLIAMPS 5000  // 5A wall adapter
#define STRIP_COLOR_ORDER NEO_BGR  // this strand (Adafruit 6026) is BGR, found with
                                   // tools/colororder. The board's sacrificial pixel (GRB)
                                   // shows wrong colors now; it only relays the data.

// Button from pin 6 to 3V: short press = next pattern, hold 1s and release = resume
// rotating, hold 3s = calibrate the LED count.
#define NEXT_BUTTON_PIN 6

// Battery: the onboard MAX17048 fuel gauge (the default for this board). The strip isn't
// on the battery, so no low-battery cutoff; with no battery the gauge reads the charger.
#define STRIP_BATTERY_CUTOFF 0

#include <Lights.h>

void setup() { lightsSetup(); }
void loop() { lightsLoop(); }
