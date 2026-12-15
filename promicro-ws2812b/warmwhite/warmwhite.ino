// All LEDs static warm white. The strip is sent its colors once, then refreshed only
// every few seconds: this strip's data line has shown glitches (stray colors) when
// updated rapidly, so fewer transmissions means fewer chances for a glitch.

#include <FastLED.h>

#define DATA_PIN 5
#define NUM_LEDS 15
#define MAX_MILLIAMPS 450  // keep well inside what USB and the board's fuse can supply

const CRGB WARM_WHITE = CRGB(255, 147, 41);  // FastLED "Candle" color temperature (~1900K)
const unsigned long REFRESH_MS = 5000;       // repairs any glitch within a few seconds

CRGB leds[NUM_LEDS];

void setup() {
  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MILLIAMPS);
  FastLED.setBrightness(128);
  fill_solid(leds, NUM_LEDS, WARM_WHITE);
}

void loop() {
  FastLED.show();
  delay(REFRESH_MS);
}
