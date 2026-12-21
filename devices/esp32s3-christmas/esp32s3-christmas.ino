// esp32s3-christmas: Feather ESP32-S3 (No PSRAM), 140-LED Christmas string on a dedicated
// 5V supply, battery attached.
// Flash: ./flash.sh esp32s3-christmas. Every setting and its default: lib/Lights/src/LightsConfig.h.

#define DEVICE_NAME "esp32s3-christmas"
#define LIGHTS_BOARD FEATHER_ESP32S3  // flash.sh reads this to pick the compiler target and upload method

// Strip
#define STRIP_DATA_PIN 12
#define STRIP_LEDS 140  // until calibrated
#define STRIP_MILLIAMPS 4000  // dedicated 5V supply

// Button from pin 6 to 3V: short press = next pattern, hold 1s and release = resume
// rotating, hold 3s = calibrate the LED count.
#define NEXT_BUTTON_PIN 6

// Battery: the onboard fuel gauge (the default for this board). It's only found with a
// battery attached; without one, the low-battery cutoff is off.

#include <Lights.h>

void setup() { lightsSetup(); }
void loop() { lightsLoop(); }
