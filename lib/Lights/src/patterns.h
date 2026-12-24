// The patterns, in sets (original, Christmas, ring Christmas, matrix Christmas: that one
// in patterns_matrix.h), and the pattern table at
// the end. Each pattern draws one frame into leds[0 .. numLeds-1]; patternStart is when
// the pattern was selected; ring patterns also use ringLeds and ringStart. Those point at the
// strip being drawn (useStrip(), strip.h), so patterns know nothing about which strip.
// Keep any state in leds[] (as comet's fading tail does), not in static variables, which
// would be shared by every strip showing the pattern.
//
// To add a pattern: write its function in its set's section and add it at the end of
// that set's list in the table. It joins the set's rotation and gets the next letter.

#pragma once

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

// ---- Ring patterns ----
// For a strip made of LED rings (STRIP<n>_RING_LEDS each, from LED STRIP<n>_RING_START;
// set STRIP<n>_PATTERN_SET PATTERNS_RINGS). A ring pattern draws LED k of ring r with
// ringLed(r, k); k wraps around the ring, so it can be any value. The LEDs before the
// first ring (a sacrificial pixel) show the rings' average color, and any LEDs after the
// last whole ring stay dark (finishRings(), run after each ring pattern draws).
//
// On a plain strip a ring pattern treats it as rings of 12, from the first LED.

uint16_t ringCount() {
  return numLeds > ringStart ? (numLeds - ringStart) / ringLeds : 0;
}

CRGB &ringLed(uint16_t r, int k) {
  int n = ringLeds;
  return leds[ringStart + r * n + ((k % n) + n) % n];
}

// travel() (1/256 LEDs) wrapped to one turn of a ring, so it fits an int32_t at any uptime.
int32_t ringTravel(uint16_t speed10) {
  return travel(millis(), speed10) % (ringLeds * 256);
}

void clearRings() {
  fill_solid(leds + ringStart, ringCount() * ringLeds, CRGB::Black);
}

// Adds color c to ring r at position pos (in 1/256 LEDs around the ring; any value),
// split between the two nearest LEDs so a moving dot glides smoothly.
void ringDot(uint16_t r, int32_t pos, CRGB c) {
  int32_t k = pos >= 0 ? pos / 256 : -((-pos + 255) / 256);  // floor
  uint8_t frac = pos - k * 256;
  CRGB a = c, b = c;
  a.nscale8_video(255 - frac);
  b.nscale8_video(frac);
  ringLed(r, k) += a;
  ringLed(r, k + 1) += b;
}

// Two-color stripes around ring r, `pairs` pairs of them per ring, with soft edges,
// turned by `shift` (1/256 LEDs).
void ringStripes(uint16_t r, CRGB a, CRGB b, uint8_t pairs, int32_t shift) {
  const int32_t period = (int32_t)ringLeds * 256 / pairs;
  for (int k = 0; k < ringLeds; k++) {
    int32_t pos = ((int32_t)k * 256 - shift) % period;
    if (pos < 0) pos += period;
    uint8_t wave = sin8(pos * 256 / period);
    int sharp = constrain(((int)wave - 128) * 3 + 128, 0, 255);
    ringLed(r, k) = blend(a, b, sharp);
  }
}

void finishRings() {
  uint16_t end = ringStart + ringCount() * ringLeds;
  if (end > numLeds) return;  // (can't happen: ringCount() rounds down)
  uint32_t sum[3] = {0, 0, 0};
  for (uint16_t i = ringStart; i < end; i++) {
    for (int ch = 0; ch < 3; ch++) sum[ch] += leds[i].raw[ch];
  }
  uint16_t lit = end - ringStart;
  CRGB avg = lit ? CRGB(sum[0] / lit, sum[1] / lit, sum[2] / lit) : CRGB::Black;
  // Never dark, so a working board shows it even with the rings unplugged.
  const uint8_t FLOOR = 120;
  uint8_t peak = avg.r > avg.g ? avg.r : avg.g;  // (not max(): it clashes with FastLED's on SAMD)
  if (avg.b > peak) peak = avg.b;
  if (peak == 0) avg = CRGB(FLOOR, FLOOR * 3 / 4, FLOOR / 2);  // warm white
  else if (peak < FLOOR) avg = CRGB(avg.r * FLOOR / peak, avg.g * FLOOR / peak, avg.b * FLOOR / peak);
  for (uint16_t i = 0; i < ringStart && i < numLeds; i++) leds[i] = avg;
  for (uint16_t i = end; i < numLeds; i++) leds[i] = CRGB::Black;
}

// A wreath on each ring: shimmering evergreen with red berries every 4th LED and gold
// glints coming and going.
void ringWreath() {
  uint32_t t = millis();
  for (uint16_t r = 0; r < ringCount(); r++) {
    for (int k = 0; k < ringLeds; k++) {
      CRGB c;
      if ((k + r) % 4 == 0) {
        c = XMAS_RED;
        c.nscale8(190 + scale8(inoise8(r * 700 + k * 90, t / 4), 65));
      } else {
        c = XMAS_GREEN;
        c.nscale8(110 + scale8(inoise8(r * 500 + k * 70, t / 6), 145));
        c = blend(c, XMAS_GOLD, twinkle(r * 16 + k, t, 60));
      }
      ringLed(r, k) = c;
    }
  }
}

// Peppermint candies: red and white swirls turning, neighboring rings in opposite
// directions, like meshing gears.
void ringPeppermint() {
  int32_t shift = ringTravel(25);
  for (uint16_t r = 0; r < ringCount(); r++) {
    ringStripes(r, CRGB(255, 255, 255), XMAS_RED, 2, r % 2 ? -shift : shift);
  }
}

// A comet chasing around each ring with a fading tail, each ring its own Christmas color,
// neighbors going opposite ways.
void ringComets() {
  static const CRGB colors[] = {XMAS_RED, XMAS_GREEN, XMAS_GOLD, XMAS_BLUE};
  fadeToBlackBy(leds + ringStart, ringCount() * ringLeds, 50);
  int32_t pos = ringTravel(90);
  for (uint16_t r = 0; r < ringCount(); r++) {
    ringDot(r, (r % 2 ? -pos : pos) + r * 3 * 256, colors[r % 4]);
  }
}

// Each ring glows one solid Christmas color; every 2s the colors crossfade over to the
// next ring along, so they march from ring to ring.
void ringColorHop() {
  static const CRGB colors[] = {XMAS_RED, XMAS_GREEN, XMAS_GOLD, XMAS_BLUE, XMAS_WARM_WHITE};
  const uint32_t STEP_MS = 2000, FADE_MS = 600;
  uint32_t t = millis() - patternStart, now = millis();
  uint32_t step = t / STEP_MS, into = t % STEP_MS;
  uint8_t mix = into < STEP_MS - FADE_MS ? 0 : (into - (STEP_MS - FADE_MS)) * 255 / FADE_MS;
  for (uint16_t r = 0; r < ringCount(); r++) {
    uint32_t i = r + 5 * 1000 - step % 5;  // ring r shows what ring r-1 showed last step
    CRGB c = blend(colors[i % 5], colors[(i - 1) % 5], ease8InOutQuad(mix));
    for (int k = 0; k < ringLeds; k++) {
      CRGB p = c;
      p.nscale8(170 + scale8(inoise8(r * 300 + k * 80, now / 5), 85));
      ringLed(r, k) = p;
    }
  }
}

// Snowflakes on midnight blue: every other LED is an arm that glows and fades with the
// rest of its flake (each ring in its own time); the LEDs between glint on their own.
void ringSnowflakes() {
  const CRGB SKY = CRGB(0, 0, 30), SNOW = CRGB(200, 220, 255);
  uint32_t t = millis();
  for (uint16_t r = 0; r < ringCount(); r++) {
    uint8_t glow = beatsin8(10, 0, 220, 0, r * 64);
    for (int k = 0; k < ringLeds; k++) {
      uint8_t amount = k % 2 == 0 ? glow : twinkle(r * 16 + k, t, 110);
      ringLed(r, k) = blend(SKY, SNOW, amount);
    }
  }
}

// Each ring fills up one LED at a time in a Christmas color, then empties from where it
// started, and goes again in the next color. The rings take turns, half a fill apart.
void ringFillDrain() {
  static const CRGB colors[] = {XMAS_RED, XMAS_GREEN, XMAS_GOLD, XMAS_BLUE};
  const uint32_t STEP_MS = 90;
  uint32_t t = millis() - patternStart;
  uint32_t n = ringLeds;
  for (uint16_t r = 0; r < ringCount(); r++) {
    uint32_t steps = t / STEP_MS + r * (n / 2);
    uint32_t cycle = steps / (2 * n), i = steps % (2 * n);
    CRGB c = colors[(cycle + r) % 4];
    for (uint32_t k = 0; k < n; k++) {
      bool on = i < n ? k <= i : k > i - n;  // filling: 0..i lit; emptying: past i-n lit
      ringLed(r, k) = on ? c : CRGB::Black;
    }
  }
}

// Red, green and gold bulbs (one every other LED) orbiting slowly, each glowing on its
// own, neighboring rings turning opposite ways.
void ringOrbitingBulbs() {
  static const CRGB colors[] = {XMAS_RED, XMAS_GREEN, XMAS_GOLD};
  uint32_t now = millis();
  int32_t shift = ringTravel(15);
  uint8_t bulbs = ringLeds / 2;
  clearRings();
  for (uint16_t r = 0; r < ringCount(); r++) {
    for (uint8_t b = 0; b < bulbs; b++) {
      CRGB c = colors[b % 3];
      c.nscale8(160 + scale8(inoise8(b * 300 + r * 1000, now / 4), 95));
      ringDot(r, b * 512 + (r % 2 ? -shift : shift) + r * 128, c);
    }
  }
}

// A wave of light rolls across the rings: each ring swells and dims in turn, red and
// green alternating, and trades colors while it's dark.
void ringWave() {
  uint32_t t = millis() / 8 + 256 * 16;
  for (uint16_t r = 0; r < ringCount(); r++) {
    uint32_t phase = t - r * 48;
    uint8_t level = cubicwave8(phase & 255);  // 0 at each cycle boundary
    CRGB c = (r + phase / 256) % 2 ? XMAS_GREEN : XMAS_RED;
    c.nscale8_video(20 + scale8(level, 235));
    for (int k = 0; k < ringLeds; k++) ringLed(r, k) = c;
  }
}

#include "patterns_matrix.h"

// ---- Pattern table ----

struct Pattern {
  const char *name;
  void (*draw)();
  unsigned long frameMs;  // how often draw() runs
  uint8_t brightness;     // 0 = STRIP_BRIGHTNESS. Mostly-dark patterns ask for more, since the
                          // current budget is shared by fewer lit LEDs.
};

// The sets, in PATTERNS_ORIGINAL, PATTERNS_XMAS, PATTERNS_RINGS, PATTERNS_MATRIX order (LightsConfig.h).
// A new pattern goes at the end of its set's list: it joins that set's rotation and gets
// the next letter. Patterns are numbered across all sets in this order (saved choices
// store that number), so add new sets after the last.

const Pattern ORIGINAL_PATTERNS[] = {  // keys 0-9 on any strip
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
};

const Pattern XMAS_PATTERNS[] = {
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

const Pattern RING_PATTERNS[] = {
  {"rings: wreaths with berries", ringWreath, 30},
  {"rings: peppermint swirls", ringPeppermint, 16},
  {"rings: comets", ringComets, 16, STRIP_SPARSE_BRIGHTNESS},
  {"rings: colors hopping ring to ring", ringColorHop, 16},
  {"rings: snowflakes", ringSnowflakes, 30},
  {"rings: fill and empty", ringFillDrain, 16},
  {"rings: orbiting bulbs", ringOrbitingBulbs, 16},
  {"rings: red/green wave", ringWave, 16},
};

const Pattern MATRIX_PATTERNS[] = {
#if MATRIX_TALL
  // Same letters as the wide list, with tall versions, then four more in place of the text.
  {"matrix: spinning star", matrixTallStar, 16},
  {"matrix: snowfall", matrixSnow, 16},
  {"matrix: candy cane stripes (climbing)", matrixCandyCane, 16},
  {"matrix: stacked peppermints", matrixPeppermintStack, 16},
  {"matrix: glass bauble", matrixBauble, 16},
  {"matrix: Christmas tree", matrixTree, 16},
  {"matrix: yule log fire", matrixFire, 16},
  {"matrix: ornaments popping", matrixBursts, 16, STRIP_SPARSE_BRIGHTNESS},
  {"matrix: red, gold and green melting", matrixPlasma, 30},
  {"matrix: pictures", matrixPictures, 16},
  {"matrix: candle", matrixCandle, 16},
  {"matrix: fireworks", matrixFireworks, 16, STRIP_SPARSE_BRIGHTNESS},
  {"matrix: winding ribbons", matrixRibbons, 16},
#else
  {"matrix: tree-topper star", matrixStar, 16},
  {"matrix: snowfall", matrixSnow, 16},
  {"matrix: candy cane stripes", matrixCandyCane, 16},
  {"matrix: peppermint swirl", matrixPeppermint, 16},
  {"matrix: glass bauble", matrixBauble, 16},
  {"matrix: tree lights", matrixTreeLights, 30},
  {"matrix: yule log fire", matrixFire, 16},
  {"matrix: ornaments popping", matrixBursts, 16, STRIP_SPARSE_BRIGHTNESS},
  {"matrix: red, gold and green melting", matrixPlasma, 30},
  {"matrix: scrolling text", matrixText, 16},
#endif
};

struct PatternSet {
  const char *name;
  const Pattern *list;
  uint8_t count;
  uint8_t first;  // number of its first pattern, counting across all sets
  bool rings;     // ring patterns: finishRings() runs after each draw
};

#define LIGHTS_COUNT(list) (sizeof(list) / sizeof(list[0]))
const uint8_t ORIGINAL_COUNT = LIGHTS_COUNT(ORIGINAL_PATTERNS);
const uint8_t XMAS_FIRST = ORIGINAL_COUNT, XMAS_COUNT = LIGHTS_COUNT(XMAS_PATTERNS);
const uint8_t RINGS_FIRST = XMAS_FIRST + XMAS_COUNT, RINGS_COUNT = LIGHTS_COUNT(RING_PATTERNS);
const uint8_t MATRIX_FIRST = RINGS_FIRST + RINGS_COUNT, MATRIX_COUNT = LIGHTS_COUNT(MATRIX_PATTERNS);
const uint8_t NUM_PATTERNS = MATRIX_FIRST + MATRIX_COUNT;
static_assert(ORIGINAL_COUNT == 10, "keys 0-9 pick the original patterns");
static_assert(XMAS_COUNT <= 26 && RINGS_COUNT <= 26 && MATRIX_COUNT <= 26, "letters A-Z pick a pattern within a set");

const PatternSet PATTERN_SETS[] = {
    {"original", ORIGINAL_PATTERNS, ORIGINAL_COUNT, 0, false},
    {"Christmas", XMAS_PATTERNS, XMAS_COUNT, XMAS_FIRST, false},
    {"ring Christmas", RING_PATTERNS, RINGS_COUNT, RINGS_FIRST, true},
    {"matrix Christmas", MATRIX_PATTERNS, MATRIX_COUNT, MATRIX_FIRST, false},
};
static_assert(LIGHTS_COUNT(PATTERN_SETS) == PATTERN_SET_COUNT, "a pattern set without a PATTERNS_ name, or the reverse");

const PatternSet &setOf(uint8_t pattern) {
  for (const PatternSet &set : PATTERN_SETS) {
    if (pattern < set.first + set.count) return set;
  }
  return PATTERN_SETS[0];
}

const Pattern &patternAt(uint8_t i) {
  const PatternSet &set = setOf(i);
  return set.list[i - set.first];
}
