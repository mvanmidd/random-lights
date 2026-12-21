// Serial commands (SERIAL_BAUD):
//   0-9   hold original pattern 0-9          A-M  hold Christmas pattern A-M
//   x     rotate the Christmas patterns (the default at boot)
//   a     cycle all patterns
//   b     battery now      h  battery history as CSV      c  clear history
//   ?     device settings, LED count and current pattern
//   r     reboot
//   k     start LED count calibration      p  "press" during calibration
//   l     forget the calibrated LED count (back to STRIP_LEDS)

#pragma once

void printPin(const char *label, int pin) {
  Serial.print(label);
  if (pin == PIN_NONE) Serial.print("none");
  else Serial.print(pin);
}

// Prints the strip's color order (e.g. ", GRB") from Adafruit_NeoPixel's encoding: the
// byte position of red, green and blue in bits 5-4, 3-2 and 1-0.
void printColorOrder() {
  char order[4] = "???";
  order[(STRIP_COLOR_ORDER >> 4) & 3] = 'R';
  order[(STRIP_COLOR_ORDER >> 2) & 3] = 'G';
  order[STRIP_COLOR_ORDER & 3] = 'B';
  Serial.print(", ");
  Serial.print(order);
}

void printStatus() {
  Serial.print(DEVICE_NAME " (" LIGHTS_BOARD_NAME "): ");
  Serial.print(numLeds);
  Serial.print(ledCountCalibrated ? " LEDs (calibrated), " : " LEDs (STRIP_LEDS; not calibrated), ");
  Serial.print(STRIP_MILLIAMPS);
  Serial.print("mA");
  printPin(", data pin ", STRIP_DATA_PIN);
  printPin(", button pin ", NEXT_BUTTON_PIN);
  if (PREV_BUTTON_PIN != PIN_NONE) printPin(", prev button pin ", PREV_BUTTON_PIN);
  printColorOrder();
  Serial.println();
  Serial.print("pattern ");
  Serial.print(current);
  Serial.print(": ");
  Serial.print(patterns[current].name);
  Serial.println(!autoCycle ? " (fixed)" : cycleFirst == XMAS_FIRST ? " (rotating Christmas)"
                                                                    : " (rotating all)");
  Serial.println(REMEMBER_PATTERN ? "remember pattern: ON" : "remember pattern: off");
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
      startCalibration();
    } else if (c == 'p') {
      calibrationPress();
    } else if (c == 'l') {
      forgetLedCount();
    } else if (c == 'r') {  // reboot, e.g. to check what REMEMBER_PATTERN restores
      Serial.println("rebooting");
      Serial.flush();
      delay(50);
      rebootBoard();
    }
  }
}
