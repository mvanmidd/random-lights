// LED strip patterns for a Pro Micro (ATmega32u4) driving a WS2812B strip.
// Auto-cycles patterns; send a digit over serial (115200) to pick one, 'a' to resume cycling.

#include <FastLED.h>

#define DATA_PIN 5
#define NUM_LEDS 30
#define MAX_MILLIAMPS 400  // keep total draw safe for USB power

CRGB leds[NUM_LEDS];

void colorCheck();
void rainbow();
void comet();
void sparkle();
void breathe();

struct Pattern {
  const char *name;
  void (*draw)();
};

Pattern patterns[] = {
  {"color check (R, G, B)", colorCheck},
  {"rainbow", rainbow},
  {"comet", comet},
  {"sparkle", sparkle},
  {"breathe", breathe},
};
const uint8_t NUM_PATTERNS = sizeof(patterns) / sizeof(patterns[0]);
const unsigned long CYCLE_MS = 10000;

uint8_t current = 0;
bool autoCycle = true;
unsigned long patternStart = 0;

void selectPattern(uint8_t i) {
  current = i % NUM_PATTERNS;
  patternStart = millis();
  FastLED.clear();
  Serial.print("pattern ");
  Serial.print(current);
  Serial.print(": ");
  Serial.println(patterns[current].name);
}

void setup() {
  Serial.begin(115200);
  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MILLIAMPS);
  FastLED.setBrightness(128);
  selectPattern(0);
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c >= '0' && c < '0' + NUM_PATTERNS) {
      autoCycle = false;
      selectPattern(c - '0');
    } else if (c == 'a') {
      autoCycle = true;
      Serial.println("auto-cycle on");
    }
  }
  if (autoCycle && millis() - patternStart > CYCLE_MS) selectPattern(current + 1);

  patterns[current].draw();
  FastLED.show();
  FastLED.delay(16);
}

// Whole strip red, then green, then blue, one second each: verifies color order.
void colorCheck() {
  static const CRGB colors[] = {CRGB::Red, CRGB::Green, CRGB::Blue};
  fill_solid(leds, NUM_LEDS, colors[((millis() - patternStart) / 1000) % 3]);
}

void rainbow() {
  fill_rainbow(leds, NUM_LEDS, millis() / 8, 255 / NUM_LEDS);
}

// A bright dot bouncing along the strip with a fading tail.
void comet() {
  fadeToBlackBy(leds, NUM_LEDS, 40);
  uint8_t pos = beatsin8(20, 0, NUM_LEDS - 1);
  leds[pos] = CHSV(millis() / 30, 200, 255);
}

void sparkle() {
  fadeToBlackBy(leds, NUM_LEDS, 20);
  if (random8() < 80) leds[random16(NUM_LEDS)] = CHSV(random8(), 180, 255);
}

void breathe() {
  fill_solid(leds, NUM_LEDS, CHSV(160, 220, beatsin8(12, 10, 255)));
}
