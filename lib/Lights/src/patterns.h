// The patterns, and the pattern table at the end. Each pattern draws one frame into
// leds[0 .. numLeds-1] (strip.h); patternStart is when the current pattern was selected.
//
// To add a Christmas pattern: write its function in the Christmas section and add it at
// the end of patterns[]. It joins the rotation and gets the next letter automatically.

#pragma once

unsigned long patternStart = 0;

// Settings for the original patterns.

// Rotating bar: green column over a blue background.
const CRGB BAR_BACKGROUND = CHSV(160, 255, 150);  // blue
const CRGB BAR_COLOR = CHSV(96, 255, 255);        // green
const int BAR_SOFT_EDGE = 1;  // columns on each side that blend from green to blue
const unsigned long BAR_COLUMN_MS = 1000;  // rotation speed: time to move one column

// Candle: warm white with a subtle, smooth flicker.
const CRGB CANDLE_WARM = CRGB(255, 147, 41);  // FastLED "Candle" color temperature (~1900K)
const CRGB CANDLE_DEEP = CRGB(255, 110, 20);  // slightly more orange, shown when dimmer
const uint8_t CANDLE_MIN = 190;               // flicker range: ~75% to 100% brightness

// Pastel bands: light blue and light green bands on opposite sides, over dim white.
const CRGB BANDS_BACKGROUND = CHSV(0, 0, 128);  // white, half the bands' brightness
const CRGB BAND_A = CHSV(150, 110, 255);        // light blue
const CRGB BAND_B = CHSV(96, 110, 255);         // light green

// ---- Original patterns (from the ESP32-S2 sketch) ----

// Warm white with a smooth random flicker: mostly shared by all LEDs (one flame), plus a
// little per-LED variation. Dimmer moments shift slightly toward orange, like a real flame.
void candle() {
  uint32_t t = millis();
  uint8_t flame = inoise8(t / 3);  // whole-flame flicker, wanders a few times a second
  for (int i = 0; i < numLeds; i++) {
    uint8_t local = inoise8(i * 60, t / 2);  // per-LED variation
    uint8_t level = (flame * 3 + local) / 4;
    CRGB c = blend(CANDLE_DEEP, CANDLE_WARM, level);
    leds[i] = c.nscale8(CANDLE_MIN + scale8(level, 255 - CANDLE_MIN));
  }
}

void solidWhite() {
  fill_solid(leds, numLeds, CRGB::White);
}

// Current rotation position (in columns, fractional) for the vertical-bar patterns:
// one column per BAR_COLUMN_MS, so bars move smoothly at any frame rate.
float barPosition() {
  return fmodf((millis() - patternStart) / (float)BAR_COLUMN_MS, STRIP_LEDS_PER_WRAP);
}

// How much LED i belongs to a vertical bar centered at `column`: 255 at the center,
// fading to 0 over BAR_SOFT_EDGE + 1 columns, wrapping around the cylinder.
uint8_t barAmount(int i, float column) {
  float d = fabsf(i % STRIP_LEDS_PER_WRAP - column);
  d = fminf(d, STRIP_LEDS_PER_WRAP - d);
  return fmaxf(0.0f, 1.0f - d / (BAR_SOFT_EDGE + 1)) * 255;
}

// A vertical green bar on a blue background, rotating around the cylinder.
void rotatingBar() {
  float column = barPosition();
  for (int i = 0; i < numLeds; i++) leds[i] = blend(BAR_BACKGROUND, BAR_COLOR, barAmount(i, column));
}

// Light blue and light green bands on opposite sides of the cylinder, rotating over a
// dim white background.
void pastelBands() {
  float a = barPosition();
  float b = fmodf(a + STRIP_LEDS_PER_WRAP / 2.0f, STRIP_LEDS_PER_WRAP);
  for (int i = 0; i < numLeds; i++) {
    CRGB c = blend(BANDS_BACKGROUND, BAND_A, barAmount(i, a));
    leds[i] = blend(c, BAND_B, barAmount(i, b));
  }
}

// All LEDs lit in a blue-green wave that steps one LED along the strip each second.
void chaser() {
  const uint8_t WAVELENGTH = 10;  // LEDs per blue-green cycle
  uint32_t step = (millis() - patternStart) / 1000;
  for (int i = 0; i < numLeds; i++) {
    uint8_t phase = (i + step) % WAVELENGTH * 256 / WAVELENGTH;
    uint8_t wave = sin8(phase);
    uint8_t hue = map(wave, 0, 255, 96, 160);  // 96 = green, 160 = blue
    leds[i] = CHSV(hue, 255, 80 + scale8(wave, 175));
  }
}

// Whole strip red, then green, then blue, one second each: verifies color order.
void colorCheck() {
  static const CRGB colors[] = {CRGB::Red, CRGB::Green, CRGB::Blue};
  fill_solid(leds, numLeds, colors[((millis() - patternStart) / 1000) % 3]);
}

void rainbow() {
  fill_rainbow(leds, numLeds, millis() / 8, numLeds < 255 ? 255 / numLeds : 1);
}

// A bright dot bouncing along the strip with a fading tail.
void comet() {
  fadeToBlackBy(leds, numLeds, 40);
  uint16_t pos = beatsin16(20, 0, numLeds - 1);  // (beatsin8 tops out at 255 LEDs)
  leds[pos] = CHSV(millis() / 30, 200, 255);
}

void sparkle() {
  fadeToBlackBy(leds, numLeds, 20);
  if (random8() < 80) leds[random16(numLeds)] = CHSV(random8(), 180, 255);
}

void breathe() {
  fill_solid(leds, numLeds, CHSV(160, 220, beatsin8(12, 10, 255)));
}

// ---- Christmas patterns ----

const CRGB XMAS_RED = CRGB(255, 0, 0);
const CRGB XMAS_GREEN = CRGB(0, 200, 20);
const CRGB XMAS_GOLD = CRGB(255, 120, 10);
const CRGB XMAS_BLUE = CRGB(0, 40, 255);
const CRGB XMAS_WARM_WHITE = CRGB(255, 170, 90);

// Repeatable pseudo-random byte for (a, b): gives each LED its own fixed "personality"
// (timing, color) without storing any per-LED state.
uint8_t hash8(uint32_t a, uint32_t b) {
  uint32_t x = a * 2654435761u ^ (b + 0x9e3779b9u) * 2246822519u;
  x ^= x >> 15;
  x *= 2246822519u;
  x ^= x >> 13;
  return x >> 24;
}

// Twinkle brightness (0-255) for LED i at time t. Each LED runs its own 2-4s cycle with
// its own offset and, in about chance/256 of its cycles, brightens quickly and fades
// out slowly, like a glint; otherwise it stays dark.
uint8_t twinkle(int i, uint32_t t, uint8_t chance) {
  uint32_t period = 2000 + hash8(i, 0) * 8;
  uint32_t local = t + hash8(i, 1) * 16;
  uint32_t cycle = local / period;
  if (hash8(i, cycle + 2) >= chance) return 0;
  uint8_t pos = (local % period) * 256 / period;
  uint8_t level = pos < 64 ? pos * 4 : 255 - (pos - 64) * 255 / 191;
  return ease8InOutQuad(level);
}

// Old-fashioned string of colored bulbs (red, green, gold, blue, warm white repeating),
// each glowing gently on its own.
void xmasBulbs() {
  static const CRGB bulbs[] = {XMAS_RED, XMAS_GREEN, XMAS_GOLD, XMAS_BLUE, XMAS_WARM_WHITE};
  uint32_t t = millis();
  for (int i = 0; i < numLeds; i++) {
    CRGB c = bulbs[i % 5];
    leds[i] = c.nscale8(150 + scale8(inoise8(i * 200, t / 6), 105));
  }
}

// Red and white stripes (4 LEDs each) with soft edges, drifting slowly along the strip.
void candyCane() {
  const CRGB WHITE = CRGB(255, 255, 255);
  uint32_t offset = millis() / 12;  // 256 units = 8 LEDs, so one LED every ~400ms
  for (int i = 0; i < numLeds; i++) {
    uint8_t wave = sin8(i * 32 + offset);
    int sharp = constrain(((int)wave - 128) * 3 + 128, 0, 255);  // crisper stripe edges
    leds[i] = blend(WHITE, XMAS_RED, sharp);
  }
}

// Midnight-blue sky with cool white flakes glinting in and out.
void snowfall() {
  const CRGB SKY = CRGB(0, 0, 30), SNOW = CRGB(200, 220, 255);
  uint32_t t = millis();
  for (int i = 0; i < numLeds; i++) leds[i] = blend(SKY, SNOW, twinkle(i, t, 90));
}

// Pairs of LEDs alternate red and green; every ~1.5s they dim, trade colors, and come
// back up, like a slow chasing light string.
void redGreenSwap() {
  int wave = (int)cos8(millis() / 12) - 128;  // full cycle ~3s: each color shows ~1.5s
  bool firstHalf = wave >= 0;
  int swing = abs(wave) * 2;
  uint8_t level = 30 + scale8(ease8InOutQuad(swing > 255 ? 255 : swing), 225);
  for (int i = 0; i < numLeds; i++) {
    bool red = ((i / 2) % 2 == 0) == firstHalf;
    CRGB c = red ? XMAS_RED : XMAS_GREEN;
    leds[i] = c.nscale8(level);
  }
}

// Warm gold shimmer, with red and green "ornaments" glinting here and there.
void goldOrnaments() {
  uint32_t t = millis();
  for (int i = 0; i < numLeds; i++) {
    CRGB gold = XMAS_GOLD;
    gold.nscale8(140 + scale8(inoise8(i * 90, t / 5), 115));
    CRGB ornament = hash8(i, 7) & 1 ? XMAS_RED : XMAS_GREEN;
    leds[i] = blend(gold, ornament, twinkle(i, t / 2, 70));  // slower glints than snow
  }
}

// ---- Christmas chasers ("trains") ----
// UP moves toward the far end of the strip (higher LED numbers), DOWN toward the board.
// Positions are tracked in 1/256-LED steps so motion stays smooth at any speed, and LEDs
// at a train's ends light partially as it glides between them.

const int UP = 1, DOWN = -1;

// Distance travelled after t ms at speed10 (tenths of an LED per second), in 1/256 LEDs.
int64_t travel(uint32_t t, uint16_t speed10) {
  return (int64_t)t * speed10 * 256 / 10000;
}

// Two-color stripes, each `width` LEDs, with soft edges, moving `dir`.
void stripes(CRGB a, CRGB b, uint8_t width, int dir, uint16_t speed10) {
  const int32_t period = 2 * width * 256;
  int32_t shift = travel(millis(), speed10) % period;
  for (int i = 0; i < numLeds; i++) {
    int32_t pos = ((int32_t)i * 256 - dir * shift) % period;
    if (pos < 0) pos += period;
    uint8_t wave = sin8(pos * 256 / period);
    int sharp = constrain(((int)wave - 128) * 3 + 128, 0, 255);  // crisper stripe edges
    leds[i] = blend(a, b, sharp);
  }
}

// Color of one LED of a train `len` LEDs long, where c is the LED's center relative to
// the train's low end (1/256 LEDs). The leading car (by `dir`) is `head`; the other cars
// alternate carA, carB. Black if the LED is off the train.
CRGB trainPixel(int32_t c, uint8_t len, int dir, CRGB head, CRGB carA, CRGB carB) {
  const int32_t L = len * 256;
  int32_t cover = c + 128 < L - c + 128 ? c + 128 : L - c + 128;  // LED's overlap with train
  if (cover <= 0) return CRGB::Black;
  int car = c < 0 ? 0 : c >= L ? len - 1 : c / 256;
  bool leading = dir == UP ? car == len - 1 : car == 0;
  CRGB color = leading ? head : car % 2 ? carB : carA;
  color.nscale8_video(cover > 255 ? 255 : cover);
  return color;
}

// Adds trains (len LEDs long, one every `spacing` LEDs) moving `dir` into leds[]; adding
// lets two sets of trains pass through each other. If `colors` is given, train k is
// solid colors[k % ncolors]; otherwise its cars alternate carA, carB.
void addTrains(uint8_t len, uint8_t spacing, int dir, uint16_t speed10, CRGB head, CRGB carA,
               CRGB carB, const CRGB *colors = nullptr, uint8_t ncolors = 0) {
  const int32_t S = spacing * 256;
  int64_t shift = travel(millis(), speed10);
  for (int i = 0; i < numLeds; i++) {
    int64_t raw = (int64_t)i * 256 + 128 - dir * shift;  // LED center in the moving frame
    int64_t k = raw >= 0 ? raw / S : -((-raw + S - 1) / S);  // which train slot (floor)
    int32_t c = raw - k * S;
    if (c >= S - 256) {  // just behind the next train's low end: belongs to that train
      c -= S;
      k++;
    }
    if (colors) {
      CRGB solid = colors[((k % ncolors) + ncolors) % ncolors];
      leds[i] += trainPixel(c, len, dir, head, solid, solid);
    } else {
      leds[i] += trainPixel(c, len, dir, head, carA, carB);
    }
  }
}

void greenWhiteStripes() {
  stripes(XMAS_GREEN, CRGB(255, 255, 255), 4, UP, 30);
}

void redGreenStripes() {
  stripes(XMAS_RED, XMAS_GREEN, 4, DOWN, 30);
}

void iceStripes() {
  stripes(CRGB(0, 60, 255), CRGB(200, 220, 255), 3, UP, 35);
}

// Red trains with warm-white headlights, five cars long, heading up.
void redTrains() {
  fill_solid(leds, numLeds, CRGB::Black);
  addTrains(5, 20, UP, 60, XMAS_WARM_WHITE, XMAS_RED, XMAS_RED);
}

// Green trains with gold headlights heading down.
void greenTrains() {
  fill_solid(leds, numLeds, CRGB::Black);
  addTrains(5, 20, DOWN, 60, XMAS_GOLD, XMAS_GREEN, XMAS_GREEN);
}

// Red trains going up and green trains going down, passing through each other.
void twoWayTrains() {
  fill_solid(leds, numLeds, CRGB::Black);
  addTrains(4, 28, UP, 50, XMAS_WARM_WHITE, XMAS_RED, XMAS_RED);
  addTrains(4, 28, DOWN, 50, XMAS_GOLD, XMAS_GREEN, XMAS_GREEN);
}

// A parade of short trains, each its own Christmas color, with white headlights.
void colorTrains() {
  static const CRGB colors[] = {XMAS_RED, XMAS_GREEN, XMAS_GOLD, XMAS_BLUE};
  fill_solid(leds, numLeds, CRGB::Black);
  addTrains(4, 14, UP, 50, CRGB(255, 255, 255), CRGB::Black, CRGB::Black, colors, 4);
}

// One red-and-white candy cane train with a gold headlight that rides all the way up
// the strip, slowing into the "station" at each end, then turns around and comes back.
void candyShuttle() {
  const uint8_t LEN = 9;
  const uint32_t TRIP_MS = 12000;  // one way
  uint32_t t = millis() % (2 * TRIP_MS);
  bool up = t < TRIP_MS;
  uint16_t eased = ease16InOutQuad((up ? t : t - TRIP_MS) * 65535 / TRIP_MS);
  uint32_t span = numLeds > LEN ? (numLeds - LEN) * 256 : 0;
  uint32_t low = span * eased / 65535;
  if (!up) low = span - low;
  for (int i = 0; i < numLeds; i++) {
    int32_t c = (int32_t)i * 256 + 128 - (int32_t)low;
    leds[i] = trainPixel(c, LEN, up ? UP : DOWN, XMAS_GOLD, XMAS_RED, CRGB(255, 255, 255));
  }
}

// ---- Pattern table ----

struct Pattern {
  const char *name;
  void (*draw)();
  unsigned long frameMs;  // how often draw() runs
  uint8_t brightness;     // 0 = STRIP_BRIGHTNESS. Mostly-dark patterns ask for more, since the
                          // current budget is shared by fewer lit LEDs.
};

Pattern patterns[] = {
  {"candle", candle, 30},
  {"solid white", solidWhite, 1000},
  {"light blue + light green bands on white", pastelBands, 100},
  {"rotating green bar on blue", rotatingBar, 100},
  {"blue-green chaser (1 step/s)", chaser, 1000},
  {"color check (R, G, B)", colorCheck, 16},
  {"rainbow", rainbow, 16},
  {"comet", comet, 16},
  {"sparkle", sparkle, 16},
  {"breathe", breathe, 16},
  // Christmas (select with 'A'-'M', rotate with 'x'); keep these last
  {"xmas: twinkling colored bulbs", xmasBulbs, 30},
  {"xmas: candy cane stripes (down)", candyCane, 30},
  {"xmas: snowfall on midnight blue", snowfall, 30},
  {"xmas: red/green swap", redGreenSwap, 30},
  {"xmas: gold with red and green ornaments", goldOrnaments, 30},
  {"xmas: green + white stripes (up)", greenWhiteStripes, 16},
  {"xmas: red + green stripes (down)", redGreenStripes, 16},
  {"xmas: icy blue + white stripes (up)", iceStripes, 16},
  {"xmas: red trains (up)", redTrains, 16, STRIP_SPARSE_BRIGHTNESS},
  {"xmas: green trains (down)", greenTrains, 16, STRIP_SPARSE_BRIGHTNESS},
  {"xmas: two-way trains (red up, green down)", twoWayTrains, 16, STRIP_SPARSE_BRIGHTNESS},
  {"xmas: colorful trains (up)", colorTrains, 16, STRIP_SPARSE_BRIGHTNESS},
  {"xmas: candy cane shuttle (up and down)", candyShuttle, 16, STRIP_SPARSE_BRIGHTNESS},
};
const uint8_t NUM_PATTERNS = sizeof(patterns) / sizeof(patterns[0]);
const uint8_t XMAS_FIRST = 10, XMAS_COUNT = NUM_PATTERNS - XMAS_FIRST;
