// Candle: warm white with a subtle, smooth flicker. Mostly shared by all LEDs (one flame),
// plus a little per-LED variation; dimmer moments shift slightly toward orange.

#include <FastLED.h>

#define DATA_PIN 5
#define NUM_LEDS 15
#define MAX_MILLIAMPS 450  // keep well inside what USB and the board's fuse can supply

const CRGB CANDLE_WARM = CRGB(255, 147, 41);  // FastLED "Candle" color temperature (~1900K)
const CRGB CANDLE_DEEP = CRGB(255, 110, 20);  // slightly more orange, shown when dimmer
const uint8_t CANDLE_MIN = 190;               // flicker range: ~75% to 100% brightness

CRGB leds[NUM_LEDS];

void setup() {
  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MILLIAMPS);
  FastLED.setBrightness(128);
}

void loop() {
  uint32_t t = millis();
  uint8_t flame = inoise8(t / 3);  // whole-flame flicker, wanders a few times a second
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t local = inoise8(i * 60, t / 2);  // per-LED variation
    uint8_t level = (flame * 3 + local) / 4;
    CRGB c = blend(CANDLE_DEEP, CANDLE_WARM, level);
    leds[i] = c.nscale8(CANDLE_MIN + scale8(level, 255 - CANDLE_MIN));
  }
  FastLED.show();
  delay(30);
}
