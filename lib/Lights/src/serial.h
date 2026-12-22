// Serial commands (SERIAL_BAUD):
//   0-9   hold original pattern 0-9
//   A-Z   hold a pattern from the strip's own pattern set: A = its first, and so on
//         (A-M are the Christmas patterns on a strip whose set is PATTERNS_XMAS)
//   x     rotate the strip's own pattern set (the default at boot)
//   a     cycle all patterns
//   b     battery now      h  battery history as CSV      c  clear history
//   ?     device settings, LED counts and current patterns
//   r     reboot
//   k     start LED count calibration      p  "press" during calibration
//   l     forget the calibrated LED count (back to STRIP_LEDS / STRIP<n>_LEDS)
//   s<n>  send the pattern and calibration commands after it to strip n only (s0 = all
//         strips, the default). E.g. "s2K" holds pattern K on strip 2. 'k' needs one strip.

#pragma once

void printPin(const char *label, int pin) {
  Serial.print(label);
  if (pin == PIN_NONE) Serial.print("none");
  else Serial.print(pin);
}

// Prints a color order (e.g. ", GRB") from Adafruit_NeoPixel's encoding: the byte
// position of red, green and blue in bits 5-4, 3-2 and 1-0.
void printColorOrder(neoPixelType order) {
  char text[4] = "???";
  text[(order >> 4) & 3] = 'R';
  text[(order >> 2) & 3] = 'G';
  text[order & 3] = 'B';
  Serial.print(", ");
  Serial.print(text);
}

// 0 = commands go to every strip, otherwise to strip serialTarget only ('s<n>').
uint8_t serialTarget = 0;

bool targeted(const LightStrip &s) {
  return serialTarget == 0 || serialTarget == s.number;
}

void printStatus() {
  Serial.print(DEVICE_NAME " (" LIGHTS_BOARD_NAME "): ");
  if (STRIP_COUNT > 1) {
    Serial.print(STRIP_COUNT);
    Serial.print(" strips sharing ");
    Serial.print(STRIP_MILLIAMPS);
    Serial.println("mA");
  }
  for (LightStrip &s : strips) {
    printStripPrefix(s);
    Serial.print(s.numLeds);
    Serial.print(s.calibrated ? " LEDs (calibrated)" : " LEDs (configured; not calibrated)");
    if (STRIP_COUNT == 1) {
      Serial.print(", ");
      Serial.print(STRIP_MILLIAMPS);
      Serial.print("mA");
    }
    printPin(", data pin ", s.dataPin);
    printPin(", button pin ", s.next.pin());
    if (s.prev.pin() != PIN_NONE) printPin(", prev button pin ", s.prev.pin());
    printColorOrder(s.colorOrder);
    Serial.print(", ");
    Serial.print(ownSet(s).name);
    Serial.print(" patterns");
    if (s.patternSet == PATTERNS_RINGS) {
      Serial.print(" (rings of ");
      Serial.print(s.ringLeds);
      Serial.print(" from LED ");
      Serial.print(s.ringStart);
      Serial.print(")");
    }
    if (s.patternSet == PATTERNS_MATRIX) {
      Serial.print(" (" + String(MATRIX_WIDTH) + " x " + String(MATRIX_HEIGHT) + " grid");
      if (MATRIX_SERPENTINE) Serial.print(", serpentine");
      if (MATRIX_ROTATION) Serial.print(", turned " + String(MATRIX_ROTATION));
      Serial.print(")");
    }
    Serial.println();
    printStripPrefix(s);
    Serial.print("pattern ");
    Serial.print(s.current);
    Serial.print(": ");
    Serial.print(patternAt(s.current).name);
    if (!s.autoCycle) Serial.println(" (fixed)");
    else if (s.cycleAll) Serial.println(" (rotating all)");
    else {
      Serial.print(" (rotating ");
      Serial.print(ownSet(s).name);
      Serial.println(")");
    }
  }
  Serial.println(REMEMBER_PATTERN ? "remember pattern: ON" : "remember pattern: off");
  if (STRIP_COUNT > 1) {
    Serial.print("serial commands go to: ");
    if (serialTarget == 0) Serial.println("all strips");
    else {
      Serial.print("strip ");
      Serial.println(serialTarget);
    }
  }
}

void handleSerial() {
  static bool pickingStrip = false;  // got 's', the strip number comes next
  while (Serial.available()) {
    char c = Serial.read();
    if (pickingStrip) {
      pickingStrip = false;
      if (c >= '0' && c <= '0' + STRIP_COUNT) {
        serialTarget = c - '0';
        if (serialTarget == 0) Serial.println("commands go to all strips");
        else {
          Serial.print("commands go to strip ");
          Serial.println(serialTarget);
        }
      } else {
        Serial.print("no such strip: s1-s");
        Serial.print(STRIP_COUNT);
        Serial.println(", or s0 for all");
      }
    } else if (c == 's') {
      pickingStrip = true;
    } else if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')) {
      for (LightStrip &s : strips) {
        if (!targeted(s) || calibrating(s)) continue;
        if (c >= 'A' && c - 'A' >= ownSet(s).count) {  // no such letter in this strip's set
          printStripPrefix(s);
          Serial.print(ownSet(s).name);
          Serial.print(" patterns are A-");
          Serial.println((char)('A' + ownSet(s).count - 1));
          continue;
        }
        holdPattern(s, c <= '9' ? c - '0' : ownSet(s).first + c - 'A');
        noteChoice(s);
      }
    } else if (c == 'a' || c == 'x') {
      for (LightStrip &s : strips) {
        if (!targeted(s) || calibrating(s)) continue;
        startRotation(s, c == 'a');
        noteChoice(s);
      }
    } else if (c == 'b') {
      Reading r;
      if (readBattery(r)) printReading(r);
      else Serial.println("no battery reading");
    } else if (c == 'h') {
      printHistory();
    } else if (c == 'c') {
      historyCount = 0;
      Serial.println("history cleared");
    } else if (c == '?') {
      printStatus();
    } else if (c == 'k') {
      if (STRIP_COUNT == 1) startCalibration(strips[0]);
      else if (serialTarget == 0) Serial.println("pick a strip to calibrate first: s1k, s2k, ...");
      else startCalibration(strips[serialTarget - 1]);
    } else if (c == 'p') {
      calibrationPress();
    } else if (c == 'l') {
      for (LightStrip &s : strips) {
        if (targeted(s)) forgetLedCount(s);
      }
    } else if (c == 'r') {  // reboot, e.g. to check what REMEMBER_PATTERN restores
      Serial.println("rebooting");
      Serial.flush();
      delay(50);
      rebootBoard();
    }
  }
}
