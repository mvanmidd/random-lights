// Bring-up sketch for the Adafruit Feather ESP32-S2: blinks the red LED, cycles the
// onboard NeoPixel through colors (via FastLED), and prints a heartbeat over serial.

#include <FastLED.h>

CRGB pixel[1];

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(NEOPIXEL_POWER, OUTPUT);
  digitalWrite(NEOPIXEL_POWER, HIGH);  // onboard NeoPixel has a switched power rail
  FastLED.addLeds<WS2812B, PIN_NEOPIXEL, GRB>(pixel, 1);
  FastLED.setBrightness(40);
}

void loop() {
  static unsigned long n = 0;
  static const CRGB colors[] = {CRGB::Red, CRGB::Green, CRGB::Blue};
  pixel[0] = colors[n % 3];
  FastLED.show();
  digitalWrite(LED_BUILTIN, n % 2);
  Serial.print("heartbeat ");
  Serial.println(n++);
  delay(500);
}
