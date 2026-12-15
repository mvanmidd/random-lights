// Strip test with Adafruit_NeoPixel instead of FastLED: if this lights the strip and
// lights/ doesn't, FastLED's SAMD21 output is the problem.
// Cycles all 60 LEDs dim red, green, blue, 1s each.
#include <Adafruit_NeoPixel.h>

Adafruit_NeoPixel strip(60, 12, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  strip.begin();
  strip.setBrightness(40);
}

void loop() {
  static const uint32_t colors[] = {0xFF0000, 0x00FF00, 0x0000FF};
  static int i = 0;
  strip.fill(colors[i]);
  strip.show();
  Serial.println(i == 0 ? "red" : i == 1 ? "green" : "blue");
  i = (i + 1) % 3;
  delay(1000);
}
