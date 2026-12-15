// All LEDs solid white at 75%. No power limit: 15 WS2812Bs at 75% white draw about
// 700mA.

#include <FastLED.h>

#define DATA_PIN 5
#define NUM_LEDS 15

CRGB leds[NUM_LEDS];

void setup() {
  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(255);
  fill_solid(leds, NUM_LEDS, CRGB(191, 191, 191));  // 75% white
}

void loop() {
  FastLED.show();  // re-sent periodically in case of glitches on the data line
  delay(100);
}
