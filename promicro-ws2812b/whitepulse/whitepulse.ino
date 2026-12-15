// All LEDs pulse together between bluish-white and a 75% white, one full cycle every
// CYCLE_MS, easing smoothly at each end. No power limit: 15 WS2812Bs at these levels
// draw about 650-750mA.

#include <FastLED.h>

#define DATA_PIN 5
#define NUM_LEDS 15

const CRGB BLUISH = CRGB(191, 191, 255);  // 75% red, 75% green, 100% blue
const CRGB WHITE = CRGB(191, 191, 191);   // 75% white
const unsigned long CYCLE_MS = 6000;      // bluish -> white -> bluish

CRGB leds[NUM_LEDS];

void setup() {
  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(255);
}

void loop() {
  float phase = (millis() % CYCLE_MS) / (float)CYCLE_MS;  // 0..1
  float amount = (1 - cosf(phase * TWO_PI)) / 2;          // 0 -> 1 -> 0, eased
  fill_solid(leds, NUM_LEDS, blend(BLUISH, WHITE, amount * 255));
  FastLED.show();
  delay(20);
}
