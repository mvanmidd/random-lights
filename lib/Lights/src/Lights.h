// Shared firmware for the random-lights boards: WS2812B patterns (with a Christmas
// rotation), buttons, serial commands, battery monitoring, and remembering the chosen
// pattern across power-downs.
//
// It's header-only, so a device sketch configures it with #defines before including it:
//
//   #define LIGHTS_BOARD FEATHER_M4      // settings: see LightsConfig.h
//   #define STRIP_DATA_PIN 12
//   #define STRIP_LEDS 130
//   #define STRIP_MILLIAMPS 5000
//   #define NEXT_BUTTON_PIN 6
//   #define STRIP_COUNT 2                // optional: more strips, see LightsConfig.h
//   #include <Lights.h>
//
//   void setup() { lightsSetup(); }
//   void loop() { lightsLoop(); }
//
// flash.sh (repo root) builds a device with this folder as an arduino-cli library.
//
// Files, in include order:
//   LightsConfig.h       every setting, its default, and sanity checks
//   platform_*.h         per chip family: USB connection state, saved settings, reboot
//   battery*.h           battery readings (VBAT divider, fuel gauge or none) and history
//   buttons.h            debounced buttons
//   strip.h              the strips: LED buffers, output, the shared current limit
//   patterns.h           the patterns and the pattern table
//   patterns_matrix.h    the matrix patterns (included by patterns.h)
//   controls.h           pattern selection, rotation, battery cutoff, buttons, saving the choice
//   calibrate.h          measuring a strip's LED count with its button
//   serial.h             serial commands

#pragma once

#include <Arduino.h>
#include "LightsConfig.h"

#include <FastLED.h>
#include <Adafruit_NeoPixel.h>

#if defined(ARDUINO_ARCH_SAMD)
#include "platform_samd.h"
#elif defined(ARDUINO_ARCH_ESP32)
#include "platform_esp32.h"
#elif defined(ARDUINO_ARCH_RP2040)
#include "platform_rp2040.h"
#else
#error "Unsupported chip family"
#endif

#include "battery.h"
#include "buttons.h"
#include "strip.h"
#include "patterns.h"
#include "controls.h"
#include "calibrate.h"
#include "serial.h"

void lightsSetup() {
  beginUsb();  // ESP32: before Serial.begin, to catch USB events
  Serial.begin(SERIAL_BAUD);
  beginBattery();
  if (STATUS_LED_PIN != PIN_NONE) pinMode(STATUS_LED_PIN, OUTPUT);
  beginButtons();

  loadLedCounts();  // calibrated LED counts, if any were saved
  beginStrips();
  // Give USB a moment to enumerate so the first battery sample knows whether it's on USB.
  for (unsigned long t = millis(); millis() - t < 300;) updateUsb();
  for (LightStrip &s : strips) {
    beginPatterns(s);
    restoreChoice(s);  // no-op unless REMEMBER_PATTERN and a choice was saved
  }
  if (usbConnected) printStatus();
}

void lightsLoop() {
  updateUsb();
  static unsigned long lastSample = 0;
  if (lastSample == 0 || millis() - lastSample >= SAMPLE_MS) {
    lastSample = millis();
    sampleBattery();
  }
  handleSerial();
  for (LightStrip &s : strips) {
    if (calibrating(s)) {
      calibrationLoop();
      continue;
    }
    handleButtons(s);
    saveChoiceIfDue(s);
    if (s.autoCycle && millis() - s.patternStart > cycleMs(s)) selectPattern(s, nextInSet(s));

    const Pattern &p = patternAt(s.current);
    if (lowBattery) {
      fill_solid(s.leds, s.numLeds, CRGB::Black);
    } else if (millis() - s.lastFrame >= p.frameMs || millis() - s.patternStart < 20) {
      s.lastFrame = millis();
      useStrip(s);
      p.draw();
      if (setOf(s.current).rings) finishRings();
    }
    s.brightness = p.brightness ? p.brightness : STRIP_BRIGHTNESS;
  }
  showStrips();
  showBatteryLed();
  delay(16);
}
