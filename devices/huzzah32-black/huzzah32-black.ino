// huzzah32-black: HUZZAH32 ESP32 Feather under a NeoPixel FeatherWing (4 x 8 grid, 32 LEDs),
// as a tree topper (the wing was on rp2040-green until 2026-12-22).
// Flash: ./flash.sh huzzah32-black. Every setting and its default: lib/Lights/src/LightsConfig.h.

#define DEVICE_NAME "huzzah32-black"
#define LIGHTS_BOARD FEATHER_ESP32  // flash.sh reads this to pick the compiler target and upload method

// The FeatherWing's data is on the pad labelled 12 = GPIO12 (set with its solder bridges).
// On the original ESP32, GPIO12 is a strapping pin: held high at power-up, the board won't
// boot. The wing's data input doesn't pull it up, so it's fine.
// Rows of 8, LED 0 at one corner, every row running the same way.
#define STRIP_DATA_PIN 12
#define STRIP_LEDS 32
#define STRIP_MAX_LEDS 32  // a fixed grid: nothing to calibrate
#define CALIBRATE_HOLD_MS 0
#define STRIP_MILLIAMPS 500  // the wing runs off the Feather's USB/battery power: stay at USB's 500mA
#define STRIP_PATTERN_SET PATTERNS_MATRIX
#define MATRIX_WIDTH 8
#define MATRIX_HEIGHT 4
// Standing on end, 4 wide x 8 tall, since 2026-12-23: the wing's left edge (the first LED of
// each row) is now the bottom. If snow falls up, this should be 90.
#define MATRIX_ROTATION 270

// No buttons: change patterns over serial (./send.sh A-M, x to rotate).
// Battery: VBAT divider on A13 (the default). No low-battery cutoff: this board can't tell
// USB power from battery.
#define STRIP_BATTERY_CUTOFF 0

#include <Lights.h>

void setup() { lightsSetup(); }
void loop() { lightsLoop(); }
