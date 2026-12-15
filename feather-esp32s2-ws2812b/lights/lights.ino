// LED strip patterns for an Adafruit Feather ESP32-S2 driving a WS2812B strip, with
// battery monitoring from the onboard fuel gauge (see battery.h).
//
// - Battery is read every 10s (for the low-battery cutoff) and logged to RAM once a
//   minute (last 12 hours), with USB state.
// - Onboard NeoPixel shows charge: green > 60%, yellow > 25%, red below; blinks on USB.
// - On battery, after LOW_READINGS_TO_CUTOFF readings in a row below LOW_BATTERY_V the
//   strip turns off, until it recovers above RESUME_BATTERY_V (or USB is connected).
// - Each pattern has its own frame interval; between frames the CPU just idles. (Real
//   light sleep would cut off USB on the ESP32-S2, and the CPU's draw is small next to
//   the LEDs' anyway.)
//
// Serial (115200): digit = pick pattern, 'a' = auto-cycle, 'b' = battery now,
// 'h' = battery history as CSV, 'c' = clear history.

#include <FastLED.h>
#include "battery.h"

#define DATA_PIN 12
#define NUM_LEDS 60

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
#define MAX_MILLIAMPS 400  // safe for USB power and gentle on the battery

const float LOW_BATTERY_V = 3.5;
const float RESUME_BATTERY_V = 3.6;
const int LOW_READINGS_TO_CUTOFF = 3;  // ignore brief sag under heavy LED load
const unsigned long SAMPLE_MS = 10000;
const unsigned long LOG_MS = 60000;
const unsigned long CYCLE_MS = 10000;

CRGB leds[NUM_LEDS];
CRGB pixel[1];  // onboard NeoPixel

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

struct Pattern {
  const char *name;
  void (*draw)();
  unsigned long frameMs;  // how often draw() runs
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
};
const uint8_t NUM_PATTERNS = sizeof(patterns) / sizeof(patterns[0]);

uint8_t current = 0;
bool autoCycle = false;
unsigned long patternStart = 0;

Reading latest;
bool haveReading = false;
bool lowBattery = false;
int lowReadings = 0;

void selectPattern(uint8_t i) {
  current = i % NUM_PATTERNS;
  patternStart = millis();
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  Serial.printf("pattern %d: %s\n", current, patterns[current].name);
}

void sampleBattery() {
  haveReading = readBattery(latest);
  if (!haveReading) {
    Serial.println("battery: no fuel gauge found on I2C (is a battery attached?)");
    return;
  }
  static unsigned long lastLog = 0;
  if (historyCount == 0 || millis() - lastLog >= LOG_MS) {
    lastLog = millis();
    recordReading(latest);
  }
  printReading(latest);

  bool wasLow = lowBattery;
  lowReadings = !latest.usb && latest.volts < LOW_BATTERY_V ? lowReadings + 1 : 0;
  if (latest.usb) lowBattery = false;
  else if (lowReadings >= LOW_READINGS_TO_CUTOFF) lowBattery = true;
  else if (latest.volts > RESUME_BATTERY_V) lowBattery = false;
  if (lowBattery != wasLow)
    Serial.println(lowBattery ? "LOW BATTERY: strip off" : "battery OK: strip back on");
}

void showBatteryPixel() {
  if (!haveReading) {
    pixel[0] = (millis() / 250) % 2 ? CRGB::Blue : CRGB::Black;  // fast blue blink: no gauge
    return;
  }
  CRGB color = latest.percent > 60 ? CRGB::Green : latest.percent > 25 ? CRGB::Yellow : CRGB::Red;
  bool blinkOff = latest.usb && (millis() / 500) % 2;
  pixel[0] = blinkOff ? CRGB::Black : color.nscale8(40);  // dim: it's just an indicator
}

void handleSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c >= '0' && c < '0' + NUM_PATTERNS) {
      autoCycle = false;
      selectPattern(c - '0');
    } else if (c == 'a') {
      autoCycle = true;
      Serial.println("auto-cycle on");
    } else if (c == 'b') {
      Reading r;
      if (readBattery(r)) printReading(r);
      else Serial.println("battery: no fuel gauge found");
    } else if (c == 'h') {
      printHistory();
    } else if (c == 'c') {
      historyCount = 0;
      Serial.println("history cleared");
    }
  }
}

void setup() {
  setCpuFrequencyMhz(80);  // plenty for this; saves power (USB still works at 80MHz)
  USB.onEvent(onUsbEvent);
  Serial.begin(115200);
  enableI2CPower();

  pinMode(NEOPIXEL_POWER, OUTPUT);
  digitalWrite(NEOPIXEL_POWER, NEOPIXEL_POWER_ON);
  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.addLeds<WS2812B, PIN_NEOPIXEL, GRB>(pixel, 1);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MILLIAMPS);
  FastLED.setBrightness(64);
  selectPattern(0);
}

void loop() {
  static unsigned long lastSample = 0;
  if (lastSample == 0 || millis() - lastSample >= SAMPLE_MS) {
    lastSample = millis();
    sampleBattery();
  }
  handleSerial();
  if (autoCycle && millis() - patternStart > CYCLE_MS) selectPattern(current + 1);

  static unsigned long lastFrame = 0;
  if (lowBattery) {
    fill_solid(leds, NUM_LEDS, CRGB::Black);
  } else if (millis() - lastFrame >= patterns[current].frameMs || millis() - patternStart < 20) {
    lastFrame = millis();
    patterns[current].draw();
  }
  showBatteryPixel();
  FastLED.show();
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
  d = min(d, LEDS_PER_WRAP - d);
  return max(0.0f, 1.0f - d / (BAR_SOFT_EDGE + 1)) * 255;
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
