// The LED buffer and output.
//
// FastLED is used for colors and pattern math only (CRGB, noise, blending). Pixels go
// out through Adafruit_NeoPixel: FastLED 3.10.9's SAMD21 output left the M0's strip
// dark, and NeoPixel works on all of these boards. Don't switch to FastLED.show()
// without testing on hardware.

#pragma once

// How many LEDs the patterns draw: STRIP_LEDS, or the calibrated count (calibrate.h).
uint16_t numLeds = STRIP_LEDS;

CRGB leds[STRIP_MAX_LEDS];
Adafruit_NeoPixel strip(STRIP_MAX_LEDS, STRIP_DATA_PIN, STRIP_COLOR_ORDER + NEO_KHZ800);

// Sets how many LEDs each show() sends data to. Only that many are sent, since the SAMD
// boards pause interrupts while sending (~30us per LED). LEDs past the end keep the last
// color they were sent, so when shrinking, they're sent black first.
void setStripLength(uint16_t n) {
  if (n == strip.numPixels()) return;
  if (n < strip.numPixels()) {
    strip.clear();
    strip.show();
  }
  strip.updateLength(n);
}

// Starts the strip with every LED STRIP_MAX_LEDS could reach dark (they keep their
// colors through a reset, e.g. from older firmware with a longer strip), then sends
// numLeds from here on.
void beginStrip() {
  strip.begin();
  strip.show();
  setStripLength(numLeds);
}

// Sends leds[] to the strip at `brightness`, dimmed further if needed to stay under
// STRIP_MILLIAMPS at 5V (FastLED's power model, as FastLED.show() would apply it).
void showStrip(uint8_t brightness) {
  uint16_t n = strip.numPixels();
  uint8_t level = calculate_max_brightness_for_power_mW(leds, n, brightness, 5 * STRIP_MILLIAMPS);
  for (uint16_t i = 0; i < n; i++) {
    CRGB c = leds[i];
    c.nscale8_video(level);
    strip.setPixelColor(i, c.r, c.g, c.b);
  }
  strip.show();
}
