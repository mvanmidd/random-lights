// The strips (STRIP_COUNT of them): each has its own LED buffer, output, LED count,
// buttons and pattern state, and all of them share the STRIP_MILLIAMPS current budget.
//
// FastLED is used for colors and pattern math only (CRGB, noise, blending). Pixels go
// out through Adafruit_NeoPixel: FastLED 3.10.9's SAMD21 output left the M0's strip
// dark, and NeoPixel works on all of these boards. Don't switch to FastLED.show()
// without testing on hardware.
//
// Patterns (patterns.h) draw into the globals leds / numLeds / patternStart below;
// useStrip() points them at one strip before its pattern draws.

#pragma once

// With several strips on an ESP32, each strip's pixels go out on an RMT channel of its
// own (sendStrip() below) rather than through Adafruit_NeoPixel's show(). The library's
// ESP32 driver shares one RMT channel among all instances, moving it to each strip's pin
// in turn, and the pin it leaves floats until that strip's next show, which can make the
// strip flicker. A single strip never moves the channel, so it keeps the library's path.
#if defined(ARDUINO_ARCH_ESP32) && STRIP_COUNT > 1
#define LIGHTS_RMT_PER_STRIP 1
#else
#define LIGHTS_RMT_PER_STRIP 0
#endif

struct LightStrip {
  LightStrip(uint8_t number, int dataPin, uint16_t defaultLeds, neoPixelType order, int nextPin, int prevPin,
             uint8_t patternSet, uint8_t ringLeds, uint16_t ringStart)
      : number(number), dataPin(dataPin), defaultLeds(defaultLeds), colorOrder(order),
        patternSet(patternSet), ringLeds(ringLeds), ringStart(ringStart),
        out(STRIP_MAX_LEDS, dataPin, order + NEO_KHZ800), next(nextPin), prev(prevPin) {}

  const uint8_t number;  // 1, 2, ... (for messages and serial 's<n>')
  const int dataPin;
  const uint16_t defaultLeds;  // STRIP_LEDS / STRIP<n>_LEDS: the count until calibrated
  const neoPixelType colorOrder;
  const uint8_t patternSet;  // PATTERNS_XMAS etc.: what it rotates through, what letters pick
  const uint8_t ringLeds;    // ring patterns: LEDs per ring...
  const uint16_t ringStart;  // ...and where the first ring starts
  Adafruit_NeoPixel out;  // also holds the pixels as sent (scaled, in color order)
  Button next, prev;

  CRGB leds[STRIP_MAX_LEDS];
  uint16_t numLeds = 0;     // LEDs the patterns draw: defaultLeds or the calibrated count
  bool calibrated = false;  // numLeds came from calibration (calibrate.h)
  uint8_t brightness = STRIP_BRIGHTNESS;  // for the next showStrips()

  // Pattern selection and rotation (controls.h)
  uint8_t current = 0;
  bool autoCycle = true;  // rotating, through...
  bool cycleAll = false;  // ...every pattern ('a'), or else its own pattern set
  unsigned long patternStart = 0;  // when the current pattern was selected
  unsigned long lastFrame = 0;     // when it last drew
  bool choicePending = false;      // a choice to save (REMEMBER_PATTERN)...
  unsigned long choiceAt = 0;      // ...made at this time

#if LIGHTS_RMT_PER_STRIP
  bool rmtReady = false;
  uint32_t lastSendUs = 0;
#endif
};

// Strip 1 uses the unnumbered settings (STRIP_DATA_PIN, NEXT_BUTTON_PIN, ...), strip n
// the STRIP<n>_ ones (LightsConfig.h).
LightStrip strips[STRIP_COUNT] = {
    {1, STRIP_DATA_PIN, STRIP_LEDS, STRIP_COLOR_ORDER, NEXT_BUTTON_PIN, PREV_BUTTON_PIN, STRIP_PATTERN_SET, STRIP_RING_LEDS, STRIP_RING_START},
#if STRIP_COUNT >= 2
    {2, STRIP2_DATA_PIN, STRIP2_LEDS, STRIP2_COLOR_ORDER, STRIP2_NEXT_BUTTON_PIN, STRIP2_PREV_BUTTON_PIN, STRIP2_PATTERN_SET, STRIP2_RING_LEDS, STRIP2_RING_START},
#endif
#if STRIP_COUNT >= 3
    {3, STRIP3_DATA_PIN, STRIP3_LEDS, STRIP3_COLOR_ORDER, STRIP3_NEXT_BUTTON_PIN, STRIP3_PREV_BUTTON_PIN, STRIP3_PATTERN_SET, STRIP3_RING_LEDS, STRIP3_RING_START},
#endif
#if STRIP_COUNT >= 4
    {4, STRIP4_DATA_PIN, STRIP4_LEDS, STRIP4_COLOR_ORDER, STRIP4_NEXT_BUTTON_PIN, STRIP4_PREV_BUTTON_PIN, STRIP4_PATTERN_SET, STRIP4_RING_LEDS, STRIP4_RING_START},
#endif
};

// ---- What the patterns draw into ----

CRGB *leds = strips[0].leds;
uint16_t numLeds = STRIP_LEDS;
unsigned long patternStart = 0;
uint8_t ringLeds = STRIP_RING_LEDS;
uint16_t ringStart = 0;

void useStrip(LightStrip &s) {
  leds = s.leds;
  numLeds = s.numLeds;
  patternStart = s.patternStart;
  ringLeds = s.ringLeds;
  ringStart = s.ringStart;
}

// "strip 2: " before a message, when there's more than one strip.
void printStripPrefix(const LightStrip &s) {
  if (STRIP_COUNT == 1) return;
  Serial.print("strip ");
  Serial.print(s.number);
  Serial.print(": ");
}

// ---- Output ----

#if LIGHTS_RMT_PER_STRIP
// Sends the strip's pixel bytes on its own RMT channel (claimed on first use; the S2 and
// S3 have 4 TX channels). WS2812 timing in 0.1us ticks, as Adafruit_NeoPixel sends it:
// a 1 bit is 0.8us high + 0.4us low, a 0 bit 0.4us + 0.8us. The line idles low.
void sendStrip(LightStrip &s) {
  static rmt_data_t symbols[STRIP_MAX_LEDS * 24];  // one per bit, shared: sends are sequential
  const uint32_t LATCH_US = 300;                   // low time between frames (WS2812B-V5: 280us)
  if (!s.rmtReady) {
    s.rmtReady = rmtInit(s.dataPin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 10000000);
    if (!s.rmtReady) return;
  }
  const uint8_t *bytes = s.out.getPixels();
  size_t count = s.out.numPixels() * 3, n = 0;
  for (size_t b = 0; b < count; b++) {
    for (int bit = 7; bit >= 0; bit--) {
      bool one = bytes[b] >> bit & 1;
      symbols[n].level0 = 1;
      symbols[n].duration0 = one ? 8 : 4;
      symbols[n].level1 = 0;
      symbols[n].duration1 = one ? 4 : 8;
      n++;
    }
  }
  while (micros() - s.lastSendUs < LATCH_US) {}
  rmtWrite(s.dataPin, symbols, n, RMT_WAIT_FOR_EVER);
  s.lastSendUs = micros();
}
#else
void sendStrip(LightStrip &s) {
  s.out.show();
}
#endif

// Sets how many LEDs each send goes to. Only that many are sent, since the SAMD boards
// pause interrupts while sending (~30us per LED). LEDs past the end keep the last color
// they were sent, so when shrinking, they're sent black first.
void setStripLength(LightStrip &s, uint16_t n) {
  if (n == s.out.numPixels()) return;
  if (n < s.out.numPixels()) {
    s.out.clear();
    sendStrip(s);
  }
  s.out.updateLength(n);
}

// Starts each strip with every LED STRIP_MAX_LEDS could reach dark (they keep their
// colors through a reset, e.g. from older firmware with a longer strip), then sends
// numLeds from here on. numLeds must be set first (loadLedCount(), calibrate.h).
void beginStrips() {
  for (LightStrip &s : strips) {
    s.out.begin();
    sendStrip(s);
    setStripLength(s, s.numLeds);
  }
}

// Sends every strip's leds[] at its brightness, dimmed if needed to keep the total under
// STRIP_MILLIAMPS at 5V (FastLED's power model, as FastLED.show() would apply it). The
// budget is split between the strips in proportion to what each would draw, so a strip
// showing a sparse pattern leaves more for the others. With one strip, that's the whole
// budget.
void showStrips() {
  const uint32_t budget_mW = 5 * (uint32_t)STRIP_MILLIAMPS;
  uint32_t want[STRIP_COUNT], total = 0;
  for (int i = 0; i < STRIP_COUNT; i++) {
    LightStrip &s = strips[i];
    want[i] = calculate_unscaled_power_mW(s.leds, s.out.numPixels()) * s.brightness / 256;
    total += want[i];
  }
  for (int i = 0; i < STRIP_COUNT; i++) {
    LightStrip &s = strips[i];
    uint16_t n = s.out.numPixels();
    uint32_t share = total ? (uint64_t)budget_mW * want[i] / total : budget_mW / STRIP_COUNT;
    uint8_t level = calculate_max_brightness_for_power_mW(s.leds, n, s.brightness, share);
    for (uint16_t p = 0; p < n; p++) {
      CRGB c = s.leds[p];
      c.nscale8_video(level);
      s.out.setPixelColor(p, c.r, c.g, c.b);
    }
    sendStrip(s);
  }
}
