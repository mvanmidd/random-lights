// rp2040-green: Feather RP2040 under a NeoPixel FeatherWing (4 x 8 grid, 32 LEDs), as a
// tree topper or ornament. Flash: ./flash.sh rp2040-green. Every setting and its default:
// lib/Lights/src/LightsConfig.h.

#define DEVICE_NAME "rp2040-green"
#define LIGHTS_BOARD FEATHER_RP2040  // flash.sh reads this to pick the compiler target and upload method

// The FeatherWing's data line is on the Feather's D6 pad (the wing's default jumper). It's
// wired in rows of 8, LED 0 at one corner, every row running the same way.
#define STRIP_DATA_PIN 8  // GPIO8 = the pad labelled D6: on the RP2040, pin numbers are GPIOs
#define STRIP_LEDS 32
#define STRIP_MAX_LEDS 32  // a fixed grid: nothing to calibrate
#define CALIBRATE_HOLD_MS 0
#define STRIP_MILLIAMPS 500  // the wing runs off the Feather's USB/battery power: stay at USB's 500mA
#define STRIP_PATTERN_SET PATTERNS_MATRIX
#define MATRIX_WIDTH 8
#define MATRIX_HEIGHT 4
#define MATRIX_ROTATION 0  // if snow falls sideways or the text runs backwards, try 90, 180 or 270

// No buttons: change patterns over serial (./send.sh A-J, x to rotate). No battery sense
// on this board.

#include <Lights.h>

void setup() { lightsSetup(); }
void loop() { lightsLoop(); }
