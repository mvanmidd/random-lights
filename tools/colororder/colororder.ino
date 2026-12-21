// Color-order test: works out a strip's color order by comparing it with a standard
// WS2812B (GRB), such as a board's sacrificial pixel at the start of the chain.
// Flash: BOARD=FEATHER_ESP32S2 ./flash.sh tools/colororder   (any LIGHTS_BOARD works)
//
// Sends pure red, green, then blue in standard GRB order, 3s each with a 1s dark gap,
// and prints each step to serial. The sacrificial pixel shows the true color; note what
// the strip shows for each. Then set STRIP_COLOR_ORDER (or STRIP_SWAP_RED_BLUE) to match.
#include <Adafruit_NeoPixel.h>

#define DATA_PIN 12
#define NUM_LEDS 120  // a bit more than the strip, so every LED gets data

Adafruit_NeoPixel strip(NUM_LEDS, DATA_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  strip.begin();
  strip.setBrightness(48);
}

void loop() {
  static const uint32_t colors[] = {0xFF0000, 0x00FF00, 0x0000FF};
  static const char *names[] = {"1: RED", "2: GREEN", "3: BLUE"};
  for (int i = 0; i < 3; i++) {
    strip.fill(colors[i]);
    strip.show();
    Serial.println(names[i]);
    delay(3000);
    strip.clear();
    strip.show();
    delay(1000);
  }
  Serial.println("--- (repeat)");
}
