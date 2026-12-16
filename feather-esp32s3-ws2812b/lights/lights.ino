// LED strip patterns for an Adafruit Feather ESP32-S3 (No PSRAM) driving a WS2812B strip,
// with battery monitoring from the onboard fuel gauge (see battery.h). Ported from
// ../../feather-m0-ws2812b/lights (same patterns, button and serial commands); the
// battery code comes from ../../feather-esp32s2-ws2812b/lights.
//
// - Battery is read every 10s (for the low-battery cutoff) and logged to RAM once a
//   minute (last 12 hours), with USB state.
// - Red LED (pin 13) shows charge every 3s: 3 blinks > 60%, 2 blinks > 25%, 1 below.
//   On USB it's inverted: mostly on, with the same number of short off-blinks.
// - On battery, after LOW_READINGS_TO_CUTOFF readings in a row below LOW_BATTERY_V the
//   strip turns off, until it recovers above RESUME_BATTERY_V (or USB is connected).
// - Each pattern has its own frame interval; between frames the CPU just idles.
//
// Serial (115200): digit = pick pattern 0-9, 'A'-'M' = pick Christmas pattern 1-13,
// 'x' = rotate through the Christmas patterns (the default at boot), 'a' = cycle all
// patterns, 'b' = battery now, 'h' = battery history as CSV, 'c' = clear history,
// '?' = current pattern and settings, 'r' = reboot.
//
// Button between pin 6 and 3V (internal pull-down, so pressed = HIGH): short press =
// next pattern in the current set (stops rotating), hold 1s = resume rotating that set.
//
// REMEMBER_PATTERN (feature flag, on by default): when 1, the last pattern choice made
// with the button or serial (a fixed pattern, or rotating) is saved to flash a few
// seconds after it's made and restored at power-up. Build with it on using
// `REMEMBER_PATTERN=0 ./flash.sh` to turn it off. Stored in NVS (Preferences), which survives reflashing.
//

// FastLED is used for colors and pattern math only; pixels go out through
// Adafruit_NeoPixel, as on the M0 (where FastLED's output didn't work).
#include <FastLED.h>
#include <Adafruit_NeoPixel.h>
#include "battery.h"

#ifndef REMEMBER_PATTERN
#define REMEMBER_PATTERN 1
#endif
#if REMEMBER_PATTERN
#include <Preferences.h>
#endif

#define DATA_PIN 12
#define STATUS_LED 13  // onboard red LED
#define BUTTON_PIN 6   // pattern-select button to 3V. Never make this pin an OUTPUT:
                       // driven LOW, a press would short 3V to ground.
const unsigned long DEBOUNCE_MS = 30, LONG_PRESS_MS = 1000;
#define NUM_LEDS 140

// Strip geometry: a spiral around a cylinder, LEDS_PER_WRAP LEDs per turn. LED i sits at
// column i % LEDS_PER_WRAP (angle around the cylinder) and row i / LEDS_PER_WRAP (height).
const int LEDS_PER_WRAP = 10;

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
#define MAX_MILLIAMPS 4000  // total strip budget (dedicated 5V supply): LEDs dim to stay under it
const uint8_t BRIGHTNESS = 64;          // default; patterns may ask for more (see Pattern)
const uint8_t SPARSE_BRIGHTNESS = 255;  // mostly-dark patterns: as bright as the budget allows

const float LOW_BATTERY_V = 3.5;
const float RESUME_BATTERY_V = 3.6;
const int LOW_READINGS_TO_CUTOFF = 3;  // ignore brief sag under heavy LED load
const unsigned long SAMPLE_MS = 10000;
const unsigned long LOG_MS = 60000;
const unsigned long CYCLE_MS = 10000;       // 'a': time per pattern when cycling all
const unsigned long XMAS_CYCLE_MS = 30000;  // 'x': time per Christmas pattern

// Christmas patterns light the first XMAS_LEDS LEDs; any beyond are kept off.
const int XMAS_LEDS = 140;

CRGB leds[NUM_LEDS];
Adafruit_NeoPixel strip(NUM_LEDS, DATA_PIN, NEO_GRB + NEO_KHZ800);

// Sends leds[] to the strip at `brightness`, dimmed further if needed to stay under
// MAX_MILLIAMPS (FastLED's power model, as FastLED.show() would apply it).
void showStrip(uint8_t brightness) {
  uint8_t level = calculate_max_brightness_for_power_mW(leds, NUM_LEDS, brightness, 5 * MAX_MILLIAMPS);
  for (int i = 0; i < NUM_LEDS; i++) {
    CRGB c = leds[i];
    c.nscale8_video(level);
    strip.setPixelColor(i, c.r, c.g, c.b);
  }
  strip.show();
}

void candle();
void solidWhite();
void pastelBands();
void rotatingBar();
void chaser();
void colorCheck();
void rainbow();
void comet();
void sparkle();
void breathe();
void xmasBulbs();
void candyCane();
void snowfall();
void redGreenSwap();
void goldOrnaments();
void greenWhiteStripes();
void redGreenStripes();
void iceStripes();
void redTrains();
void greenTrains();
void twoWayTrains();
void colorTrains();
void candyShuttle();

struct Pattern {
  const char *name;
  void (*draw)();
  unsigned long frameMs;  // how often draw() runs
  uint8_t brightness;     // 0 = BRIGHTNESS. Mostly-dark patterns ask for more, since the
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
  // Christmas (select with 'A'-'M', rotate with 'x')
  {"xmas: twinkling colored bulbs", xmasBulbs, 30},
  {"xmas: candy cane stripes (down)", candyCane, 30},
  {"xmas: snowfall on midnight blue", snowfall, 30},
  {"xmas: red/green swap", redGreenSwap, 30},
  {"xmas: gold with red and green ornaments", goldOrnaments, 30},
  {"xmas: green + white stripes (up)", greenWhiteStripes, 16},
  {"xmas: red + green stripes (down)", redGreenStripes, 16},
  {"xmas: icy blue + white stripes (up)", iceStripes, 16},
  {"xmas: red trains (up)", redTrains, 16, SPARSE_BRIGHTNESS},
  {"xmas: green trains (down)", greenTrains, 16, SPARSE_BRIGHTNESS},
  {"xmas: two-way trains (red up, green down)", twoWayTrains, 16, SPARSE_BRIGHTNESS},
  {"xmas: colorful trains (up)", colorTrains, 16, SPARSE_BRIGHTNESS},
  {"xmas: candy cane shuttle (up and down)", candyShuttle, 16, SPARSE_BRIGHTNESS},
};
const uint8_t NUM_PATTERNS = sizeof(patterns) / sizeof(patterns[0]);
const uint8_t XMAS_FIRST = 10, XMAS_COUNT = NUM_PATTERNS - XMAS_FIRST;

uint8_t current = XMAS_FIRST;
// Auto-cycle runs through patterns cycleFirst .. cycleFirst + cycleCount - 1.
bool autoCycle = true;
uint8_t cycleFirst = XMAS_FIRST, cycleCount = XMAS_COUNT;
unsigned long cycleMs = XMAS_CYCLE_MS;
unsigned long patternStart = 0;

Reading latest;
bool haveReading = false;
bool lowBattery = false;
int lowReadings = 0;

void selectPattern(uint8_t i) {
  current = i % NUM_PATTERNS;
  patternStart = millis();
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  if (!usbConnected) return;  // see sampleBattery()
  Serial.print("pattern ");
  Serial.print(current);
  Serial.print(": ");
  Serial.println(patterns[current].name);
}

void sampleBattery() {
  haveReading = readBattery(latest);
  if (!haveReading) {  // no gauge answers without a battery attached (e.g. on mains power)
    lowBattery = false;
    return;
  }
  static unsigned long lastLog = 0;
  if (historyCount == 0 || millis() - lastLog >= LOG_MS) {
    lastLog = millis();
    recordReading(latest);
  }
  // Serial writes stall ~70ms when nothing is listening, so only print on USB.
  if (usbConnected) printReading(latest);

  bool wasLow = lowBattery;
  lowReadings = !latest.usb && latest.volts < LOW_BATTERY_V ? lowReadings + 1 : 0;
  if (latest.usb) lowBattery = false;
  else if (lowReadings >= LOW_READINGS_TO_CUTOFF) lowBattery = true;
  else if (latest.volts > RESUME_BATTERY_V) lowBattery = false;
  if (lowBattery != wasLow && usbConnected)
    Serial.println(lowBattery ? "LOW BATTERY: strip off" : "battery OK: strip back on");
}

// Every 3s: N short blinks for the charge level (inverted on USB).
void showBatteryLed() {
  const unsigned long PERIOD_MS = 3000, BLINK_MS = 150, GAP_MS = 250;
  int blinks = !haveReading ? 0 : latest.percent > 60 ? 3 : latest.percent > 25 ? 2 : 1;
  unsigned long t = millis() % PERIOD_MS;
  bool blink = t < blinks * (BLINK_MS + GAP_MS) && t % (BLINK_MS + GAP_MS) < BLINK_MS;
  digitalWrite(STATUS_LED, usbConnected ? !blink : blink);
}

// ---- Remembering the last choice (REMEMBER_PATTERN) ----
// Saved only when someone chooses (button or serial), never on automatic rotation, and
// only after SAVE_DELAY_MS without another choice, so tapping through patterns costs one
// flash write (NVS spreads writes out, but there's no reason to write more than needed).

const unsigned long SAVE_DELAY_MS = 5000;
bool choicePending = false;
unsigned long choiceAt = 0;

void noteChoice() {
  choicePending = true;
  choiceAt = millis();
}

#if REMEMBER_PATTERN
struct SavedChoice {
  uint32_t magic;   // SAVED_MAGIC when valid (flash reads as 0 after an upload)
  uint8_t mode;     // 0 = fixed pattern, 1 = rotate Christmas, 2 = rotate all
  uint8_t pattern;  // for mode 0

  // (A member so Arduino's auto-generated prototypes don't land above this struct.)
  static SavedChoice load() {
    SavedChoice c = {0, 0, 0};
    Preferences prefs;
    prefs.begin("lights", true);
    prefs.getBytes("choice", &c, sizeof(c));
    prefs.end();
    return c;
  }
};
const uint32_t SAVED_MAGIC = 0x58A5C001;

void saveChoiceIfDue() {
  if (!choicePending || millis() - choiceAt < SAVE_DELAY_MS) return;
  choicePending = false;
  SavedChoice c = {SAVED_MAGIC, 0, current};
  if (autoCycle) c.mode = cycleFirst == XMAS_FIRST ? 1 : 2;
  SavedChoice old = SavedChoice::load();
  if (old.magic == c.magic && old.mode == c.mode && (c.mode != 0 || old.pattern == c.pattern)) return;
  Preferences prefs;
  prefs.begin("lights", false);
  prefs.putBytes("choice", &c, sizeof(c));
  prefs.end();
  if (usbConnected) Serial.println("saved pattern choice");
}

void startRotation(bool xmas);

void restoreChoice() {
  SavedChoice c = SavedChoice::load();
  if (c.magic != SAVED_MAGIC) return;
  if (c.mode == 1 || c.mode == 2) {
    startRotation(c.mode == 1);
  } else if (c.mode == 0 && c.pattern < NUM_PATTERNS) {
    autoCycle = false;
    selectPattern(c.pattern);
  }
}
#else
void saveChoiceIfDue() { choicePending = false; }
void restoreChoice() {}
#endif

// The pattern after the current one within the rotation set (the set's first pattern if
// the current one was picked from outside it).
uint8_t nextInSet() {
  if (current < cycleFirst || current >= cycleFirst + cycleCount) return cycleFirst;
  return cycleFirst + (current - cycleFirst + 1) % cycleCount;
}

void startRotation(bool xmas) {
  autoCycle = true;
  cycleFirst = xmas ? XMAS_FIRST : 0;
  cycleCount = xmas ? XMAS_COUNT : NUM_PATTERNS;
  cycleMs = xmas ? XMAS_CYCLE_MS : CYCLE_MS;
  selectPattern(cycleFirst);
  if (usbConnected) Serial.println(xmas ? "rotating Christmas patterns" : "auto-cycle on (all patterns)");
}

// Debounced button: short press (released before LONG_PRESS_MS) = next pattern and stop
// rotating; held LONG_PRESS_MS = resume rotating the current set (fires while held).
void handleButton() {
  static bool lastRaw = LOW, pressed = false, longFired = false;
  static unsigned long changedAt = 0, pressedAt = 0;
  bool raw = digitalRead(BUTTON_PIN);
  if (raw != lastRaw) {
    lastRaw = raw;
    changedAt = millis();
  }
  if (millis() - changedAt >= DEBOUNCE_MS && (raw == HIGH) != pressed) {
    pressed = raw == HIGH;
    if (pressed) {
      pressedAt = millis();
      longFired = false;
    } else if (!longFired) {
      autoCycle = false;
      selectPattern(nextInSet());
      noteChoice();
    }
  }
  if (pressed && !longFired && millis() - pressedAt >= LONG_PRESS_MS) {
    longFired = true;
    startRotation(cycleFirst == XMAS_FIRST);
    noteChoice();
  }
}

void handleSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c >= '0' && c <= '9') {
      autoCycle = false;
      selectPattern(c - '0');
      noteChoice();
    } else if (c >= 'A' && c < 'A' + XMAS_COUNT) {
      autoCycle = false;
      selectPattern(XMAS_FIRST + c - 'A');
      noteChoice();
    } else if (c == 'a' || c == 'x') {
      startRotation(c == 'x');
      noteChoice();
    } else if (c == 'b') {
      Reading r;
      readBattery(r);
      printReading(r);
    } else if (c == 'h') {
      printHistory();
    } else if (c == 'c') {
      historyCount = 0;
      Serial.println("history cleared");
    } else if (c == '?') {
      Serial.print("pattern ");
      Serial.print(current);
      Serial.print(": ");
      Serial.print(patterns[current].name);
      Serial.println(!autoCycle ? " (fixed)" : cycleFirst == XMAS_FIRST ? " (rotating Christmas)"
                                                                        : " (rotating all)");
      Serial.println(REMEMBER_PATTERN ? "remember pattern: ON" : "remember pattern: off");
    } else if (c == 'r') {  // reboot, e.g. to check what REMEMBER_PATTERN restores
      Serial.println("rebooting");
      Serial.flush();
      delay(50);
      ESP.restart();
    }
  }
}

void setup() {
  beginBattery();  // before Serial.begin, to catch USB events
  Serial.begin(115200);
  pinMode(STATUS_LED, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLDOWN);

  strip.begin();
  // Give USB a moment to enumerate so the first battery sample knows whether it's on USB.
  for (unsigned long t = millis(); millis() - t < 300;) updateUsb();
  selectPattern(XMAS_FIRST);
  restoreChoice();  // no-op unless REMEMBER_PATTERN and a choice was saved
  if (usbConnected) Serial.println(REMEMBER_PATTERN ? "remember pattern: ON" : "remember pattern: off");
}

void loop() {
  updateUsb();
  static unsigned long lastSample = 0;
  if (lastSample == 0 || millis() - lastSample >= SAMPLE_MS) {
    lastSample = millis();
    sampleBattery();
  }
  handleSerial();
  handleButton();
  saveChoiceIfDue();
  if (autoCycle && millis() - patternStart > cycleMs) selectPattern(nextInSet());

  static unsigned long lastFrame = 0;
  if (lowBattery) {
    fill_solid(leds, NUM_LEDS, CRGB::Black);
  } else if (millis() - lastFrame >= patterns[current].frameMs || millis() - patternStart < 20) {
    lastFrame = millis();
    patterns[current].draw();
  }
  showBatteryLed();
  showStrip(patterns[current].brightness ? patterns[current].brightness : BRIGHTNESS);
  delay(16);
}

// ---- Patterns ----

// Warm white with a smooth random flicker: mostly shared by all LEDs (one flame), plus a
// little per-LED variation. Dimmer moments shift slightly toward orange, like a real flame.
void candle() {
  uint32_t t = millis();
  uint8_t flame = inoise8(t / 3);  // whole-flame flicker, wanders a few times a second
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t local = inoise8(i * 60, t / 2);  // per-LED variation
    uint8_t level = (flame * 3 + local) / 4;
    CRGB c = blend(CANDLE_DEEP, CANDLE_WARM, level);
    leds[i] = c.nscale8(CANDLE_MIN + scale8(level, 255 - CANDLE_MIN));
  }
}

void solidWhite() {
  fill_solid(leds, NUM_LEDS, CRGB::White);
}

// Current rotation position (in columns, fractional) for the vertical-bar patterns:
// one column per BAR_COLUMN_MS, so bars move smoothly at any frame rate.
float barPosition() {
  return fmodf((millis() - patternStart) / (float)BAR_COLUMN_MS, LEDS_PER_WRAP);
}

// How much LED i belongs to a vertical bar centered at `column`: 255 at the center,
// fading to 0 over BAR_SOFT_EDGE + 1 columns, wrapping around the cylinder.
uint8_t barAmount(int i, float column) {
  float d = fabsf(i % LEDS_PER_WRAP - column);
  d = fminf(d, LEDS_PER_WRAP - d);
  return fmaxf(0.0f, 1.0f - d / (BAR_SOFT_EDGE + 1)) * 255;
}

// A vertical green bar on a blue background, rotating around the cylinder.
void rotatingBar() {
  float column = barPosition();
  for (int i = 0; i < NUM_LEDS; i++) leds[i] = blend(BAR_BACKGROUND, BAR_COLOR, barAmount(i, column));
}

// Light blue and light green bands on opposite sides of the cylinder, rotating over a
// dim white background.
void pastelBands() {
  float a = barPosition();
  float b = fmodf(a + LEDS_PER_WRAP / 2.0f, LEDS_PER_WRAP);
  for (int i = 0; i < NUM_LEDS; i++) {
    CRGB c = blend(BANDS_BACKGROUND, BAND_A, barAmount(i, a));
    leds[i] = blend(c, BAND_B, barAmount(i, b));
  }
}

// All LEDs lit in a blue-green wave that steps one LED along the strip each second.
void chaser() {
  const uint8_t WAVELENGTH = 10;  // LEDs per blue-green cycle
  uint32_t step = (millis() - patternStart) / 1000;
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t phase = (i + step) % WAVELENGTH * 256 / WAVELENGTH;
    uint8_t wave = sin8(phase);
    uint8_t hue = map(wave, 0, 255, 96, 160);  // 96 = green, 160 = blue
    leds[i] = CHSV(hue, 255, 80 + scale8(wave, 175));
  }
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

// ---- Christmas patterns (first XMAS_LEDS LEDs) ----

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

void clearBeyondXmas() {
  fill_solid(leds + XMAS_LEDS, NUM_LEDS - XMAS_LEDS, CRGB::Black);
}

// Old-fashioned string of colored bulbs (red, green, gold, blue, warm white repeating),
// each glowing gently on its own.
void xmasBulbs() {
  static const CRGB bulbs[] = {XMAS_RED, XMAS_GREEN, XMAS_GOLD, XMAS_BLUE, XMAS_WARM_WHITE};
  uint32_t t = millis();
  for (int i = 0; i < XMAS_LEDS; i++) {
    CRGB c = bulbs[i % 5];
    leds[i] = c.nscale8(150 + scale8(inoise8(i * 200, t / 6), 105));
  }
  clearBeyondXmas();
}

// Red and white stripes (4 LEDs each) with soft edges, drifting slowly along the strip.
void candyCane() {
  const CRGB WHITE = CRGB(255, 255, 255);
  uint32_t offset = millis() / 12;  // 256 units = 8 LEDs, so one LED every ~400ms
  for (int i = 0; i < XMAS_LEDS; i++) {
    uint8_t wave = sin8(i * 32 + offset);
    int sharp = constrain(((int)wave - 128) * 3 + 128, 0, 255);  // crisper stripe edges
    leds[i] = blend(WHITE, XMAS_RED, sharp);
  }
  clearBeyondXmas();
}

// Midnight-blue sky with cool white flakes glinting in and out.
void snowfall() {
  const CRGB SKY = CRGB(0, 0, 30), SNOW = CRGB(200, 220, 255);
  uint32_t t = millis();
  for (int i = 0; i < XMAS_LEDS; i++) leds[i] = blend(SKY, SNOW, twinkle(i, t, 90));
  clearBeyondXmas();
}

// Pairs of LEDs alternate red and green; every ~1.5s they dim, trade colors, and come
// back up, like a slow chasing light string.
void redGreenSwap() {
  int wave = (int)cos8(millis() / 12) - 128;  // full cycle ~3s: each color shows ~1.5s
  bool firstHalf = wave >= 0;
  int swing = abs(wave) * 2;
  uint8_t level = 30 + scale8(ease8InOutQuad(swing > 255 ? 255 : swing), 225);
  for (int i = 0; i < XMAS_LEDS; i++) {
    bool red = ((i / 2) % 2 == 0) == firstHalf;
    CRGB c = red ? XMAS_RED : XMAS_GREEN;
    leds[i] = c.nscale8(level);
  }
  clearBeyondXmas();
}

// Warm gold shimmer, with red and green "ornaments" glinting here and there.
void goldOrnaments() {
  uint32_t t = millis();
  for (int i = 0; i < XMAS_LEDS; i++) {
    CRGB gold = XMAS_GOLD;
    gold.nscale8(140 + scale8(inoise8(i * 90, t / 5), 115));
    CRGB ornament = hash8(i, 7) & 1 ? XMAS_RED : XMAS_GREEN;
    leds[i] = blend(gold, ornament, twinkle(i, t / 2, 70));  // slower glints than snow
  }
  clearBeyondXmas();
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
  for (int i = 0; i < XMAS_LEDS; i++) {
    int32_t pos = ((int32_t)i * 256 - dir * shift) % period;
    if (pos < 0) pos += period;
    uint8_t wave = sin8(pos * 256 / period);
    int sharp = constrain(((int)wave - 128) * 3 + 128, 0, 255);  // crisper stripe edges
    leds[i] = blend(a, b, sharp);
  }
  clearBeyondXmas();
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
  for (int i = 0; i < XMAS_LEDS; i++) {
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
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  addTrains(5, 20, UP, 60, XMAS_WARM_WHITE, XMAS_RED, XMAS_RED);
  clearBeyondXmas();
}

// Green trains with gold headlights heading down.
void greenTrains() {
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  addTrains(5, 20, DOWN, 60, XMAS_GOLD, XMAS_GREEN, XMAS_GREEN);
  clearBeyondXmas();
}

// Red trains going up and green trains going down, passing through each other.
void twoWayTrains() {
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  addTrains(4, 28, UP, 50, XMAS_WARM_WHITE, XMAS_RED, XMAS_RED);
  addTrains(4, 28, DOWN, 50, XMAS_GOLD, XMAS_GREEN, XMAS_GREEN);
  clearBeyondXmas();
}

// A parade of short trains, each its own Christmas color, with white headlights.
void colorTrains() {
  static const CRGB colors[] = {XMAS_RED, XMAS_GREEN, XMAS_GOLD, XMAS_BLUE};
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  addTrains(4, 14, UP, 50, CRGB(255, 255, 255), CRGB::Black, CRGB::Black, colors, 4);
  clearBeyondXmas();
}

// One red-and-white candy cane train with a gold headlight that rides all the way up
// the strip, slowing into the "station" at each end, then turns around and comes back.
void candyShuttle() {
  const uint8_t LEN = 9;
  const uint32_t TRIP_MS = 12000;  // one way
  uint32_t t = millis() % (2 * TRIP_MS);
  bool up = t < TRIP_MS;
  uint16_t eased = ease16InOutQuad((up ? t : t - TRIP_MS) * 65535 / TRIP_MS);
  uint32_t span = (XMAS_LEDS - LEN) * 256;
  uint32_t low = span * eased / 65535;
  if (!up) low = span - low;
  for (int i = 0; i < XMAS_LEDS; i++) {
    int32_t c = (int32_t)i * 256 + 128 - (int32_t)low;
    leds[i] = trainPixel(c, LEN, up ? UP : DOWN, XMAS_GOLD, XMAS_RED, CRGB(255, 255, 255));
  }
  clearBeyondXmas();
}
