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
//   strip.h              the LED buffer and output, with the current limit
//   patterns.h           the patterns and the pattern table
//   controls.h           pattern selection, rotation, battery cutoff, buttons, saving the choice
//   calibrate.h          measuring the strip's LED count with the button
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
#else
#error "Unsupported chip family"
#endif

#include "battery.h"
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

  loadLedCount();  // the calibrated LED count, if one was saved
  beginStrip();
  // Give USB a moment to enumerate so the first battery sample knows whether it's on USB.
  for (unsigned long t = millis(); millis() - t < 300;) updateUsb();
  selectPattern(XMAS_FIRST);
  restoreChoice();  // no-op unless REMEMBER_PATTERN and a choice was saved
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
  if (calibrating()) {
    calibrationLoop();
  } else {
    handleButtons();
    saveChoiceIfDue();
    if (autoCycle && millis() - patternStart > cycleMs) selectPattern(nextInSet());

    static unsigned long lastFrame = 0;
    if (lowBattery) {
      fill_solid(leds, numLeds, CRGB::Black);
    } else if (millis() - lastFrame >= patterns[current].frameMs || millis() - patternStart < 20) {
      lastFrame = millis();
      patterns[current].draw();
    }
    showStrip(patterns[current].brightness ? patterns[current].brightness : STRIP_BRIGHTNESS);
  }
  showBatteryLed();
  delay(16);
}
