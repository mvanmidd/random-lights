// Pattern selection and rotation, the battery monitor and low-battery cutoff, buttons,
// serial commands, and remembering the last choice (REMEMBER_PATTERN).
//
// Serial (SERIAL_BAUD): digit = pick pattern 0-9, 'A'-'M' = pick Christmas pattern,
// 'x' = rotate through the Christmas patterns (the default at boot), 'a' = cycle all
// patterns, 'b' = battery now, 'h' = battery history as CSV, 'c' = clear history,
// '?' = device settings and current pattern, 'r' = reboot.
//
// Buttons: short press = next (NEXT_BUTTON_PIN) or previous (PREV_BUTTON_PIN) pattern in the
// current set, which stops rotating; hold BUTTON_LONG_PRESS_MS = resume rotating that set.

#pragma once

// ---- Current pattern and rotation ----

uint8_t current = XMAS_FIRST;
// Auto-cycle runs through patterns cycleFirst .. cycleFirst + cycleCount - 1.
bool autoCycle = true;
uint8_t cycleFirst = XMAS_FIRST, cycleCount = XMAS_COUNT;
unsigned long cycleMs = XMAS_CYCLE_MS;

void selectPattern(uint8_t i) {
  current = i % NUM_PATTERNS;
  patternStart = millis();
  fill_solid(leds, STRIP_MAX_LEDS, CRGB::Black);
  if (!usbConnected) return;  // see sampleBattery()
  Serial.print("pattern ");
  Serial.print(current);
  Serial.print(": ");
  Serial.println(patterns[current].name);
}

bool inSet(uint8_t i) {
  return i >= cycleFirst && i < cycleFirst + cycleCount;
}

// The pattern after the current one within the rotation set (the set's first pattern if
// the current one was picked from outside it).
uint8_t nextInSet() {
  if (!inSet(current)) return cycleFirst;
  return cycleFirst + (current - cycleFirst + 1) % cycleCount;
}

// The pattern before the current one within the rotation set (the set's last pattern if
// the current one was picked from outside it).
uint8_t prevInSet() {
  if (!inSet(current)) return cycleFirst + cycleCount - 1;
  return cycleFirst + (current - cycleFirst + cycleCount - 1) % cycleCount;
}

void startRotation(bool xmas) {
  autoCycle = true;
  cycleFirst = xmas ? XMAS_FIRST : 0;
  cycleCount = xmas ? XMAS_COUNT : NUM_PATTERNS;
  cycleMs = xmas ? XMAS_CYCLE_MS : CYCLE_MS;
  selectPattern(cycleFirst);
  if (usbConnected) Serial.println(xmas ? "rotating Christmas patterns" : "auto-cycle on (all patterns)");
}

// ---- Battery ----

Reading latest;
bool haveReading = false;
bool lowBattery = false;
int lowReadings = 0;

void sampleBattery() {
  haveReading = readBattery(latest);
  if (!haveReading) {  // no battery monitor, or no fuel gauge (no battery attached)
    lowBattery = false;
    return;
  }
  static unsigned long lastLog = 0;
  if (historyCount == 0 || millis() - lastLog >= LOG_MS) {
    lastLog = millis();
    recordReading(latest);
  }
  // Serial writes stall ~70ms on the SAMD boards when nothing is listening, so only
  // print on USB.
  if (usbConnected) printReading(latest);

  bool wasLow = lowBattery;
  lowReadings = !latest.usb && latest.volts < LOW_BATTERY_V ? lowReadings + 1 : 0;
  if (latest.usb || !STRIP_BATTERY_CUTOFF) lowBattery = false;
  else if (lowReadings >= LOW_READINGS_TO_CUTOFF) lowBattery = true;
  else if (latest.volts > RESUME_BATTERY_V) lowBattery = false;
  if (lowBattery != wasLow && usbConnected)
    Serial.println(lowBattery ? "LOW BATTERY: strip off" : "battery OK: strip back on");
}

// Every 3s: N short blinks for the charge level (inverted on USB).
void showBatteryLed() {
  if (STATUS_LED_PIN == PIN_NONE) return;
  const unsigned long PERIOD_MS = 3000, BLINK_MS = 150, GAP_MS = 250;
  int blinks = !haveReading ? 0 : latest.percent > 60 ? 3 : latest.percent > 25 ? 2 : 1;
  unsigned long t = millis() % PERIOD_MS;
  bool blink = t < blinks * (BLINK_MS + GAP_MS) && t % (BLINK_MS + GAP_MS) < BLINK_MS;
  digitalWrite(STATUS_LED_PIN, usbConnected ? !blink : blink);
}

// ---- Remembering the last choice (REMEMBER_PATTERN) ----
// Saved only when someone chooses (button or serial), never on automatic rotation, and
// only after SAVE_DELAY_MS without another choice, so tapping through patterns costs one
// write. Skipped if nothing changed.

bool choicePending = false;
unsigned long choiceAt = 0;

void noteChoice() {
  choicePending = true;
  choiceAt = millis();
}

#if REMEMBER_PATTERN
struct SavedChoice {
  uint32_t magic;   // SAVED_MAGIC when valid (storage reads as zeros when nothing's saved)
  uint8_t mode;     // 0 = fixed pattern, 1 = rotate Christmas, 2 = rotate all
  uint8_t pattern;  // for mode 0
};
const uint32_t SAVED_MAGIC = 0x58A5C001;
DEFINE_SAVED(choice, SavedChoice);

void saveChoiceIfDue() {
  if (!choicePending || millis() - choiceAt < SAVE_DELAY_MS) return;
  choicePending = false;
  SavedChoice c = {SAVED_MAGIC, 0, current};
  if (autoCycle) c.mode = cycleFirst == XMAS_FIRST ? 1 : 2;
  SavedChoice old = choice.read();
  if (old.magic == c.magic && old.mode == c.mode && (c.mode != 0 || old.pattern == c.pattern)) return;
  choice.write(c);
  if (usbConnected) Serial.println("saved pattern choice");
}

void restoreChoice() {
  SavedChoice c = choice.read();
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

// ---- Buttons ----

enum ButtonEvent {
  BUTTON_NONE,
  BUTTON_DOWN,   // pressed (debounced); pressedAt() is when the contact closed
  BUTTON_SHORT,  // released before BUTTON_LONG_PRESS_MS
  BUTTON_LONG,   // released after BUTTON_LONG_PRESS_MS, before CALIBRATE_HOLD_MS
  BUTTON_HOLD,   // held CALIBRATE_HOLD_MS (fires while held; its release reports nothing)
};

// A debounced button. Call update() every loop; it returns at most one event.
class Button {
 public:
  explicit Button(int pin) : pin_(pin) {}

  void begin() {
    if (pin_ != PIN_NONE) pinMode(pin_, BUTTON_WIRING == BUTTON_TO_GND ? INPUT_PULLUP : INPUT_PULLDOWN);
  }

  ButtonEvent update() {
    if (pin_ == PIN_NONE) return BUTTON_NONE;
    bool raw = digitalRead(pin_) == (BUTTON_WIRING == BUTTON_TO_GND ? LOW : HIGH);
    if (raw != lastRaw_) {
      lastRaw_ = raw;
      changedAt_ = millis();
    }
    if (millis() - changedAt_ >= BUTTON_DEBOUNCE_MS && raw != pressed_) {
      pressed_ = raw;
      if (pressed_) {
        pressedAt_ = changedAt_;  // when the contact closed, not when debouncing finished
        holdFired_ = false;
        return BUTTON_DOWN;
      }
      if (holdFired_) return BUTTON_NONE;
      return changedAt_ - pressedAt_ >= BUTTON_LONG_PRESS_MS ? BUTTON_LONG : BUTTON_SHORT;
    }
    if (pressed_ && !holdFired_ && CALIBRATE_HOLD_MS > 0 && millis() - pressedAt_ >= CALIBRATE_HOLD_MS) {
      holdFired_ = true;
      return BUTTON_HOLD;
    }
    return BUTTON_NONE;
  }

  // The current press's release reports nothing (for presses used by calibration).
  void ignoreRelease() { holdFired_ = true; }

  bool isDown() const { return pressed_; }
  unsigned long pressedAt() const { return pressedAt_; }

 private:
  int pin_;
  bool lastRaw_ = false, pressed_ = false, holdFired_ = false;
  unsigned long changedAt_ = 0, pressedAt_ = 0;
};

Button nextButton(NEXT_BUTTON_PIN), prevButton(PREV_BUTTON_PIN);

void beginButtons() {
  nextButton.begin();
  prevButton.begin();
}

void startCalibration();  // calibrate.h

// Normal operation (calibration reads the buttons itself while it runs).
void handleButtons() {
  ButtonEvent next = nextButton.update(), prev = prevButton.update();
  if (next == BUTTON_SHORT || prev == BUTTON_SHORT) {
    autoCycle = false;
    selectPattern(next == BUTTON_SHORT ? nextInSet() : prevInSet());
    noteChoice();
  } else if (next == BUTTON_LONG || prev == BUTTON_LONG) {
    startRotation(cycleFirst == XMAS_FIRST);
    noteChoice();
  } else if (next == BUTTON_HOLD || prev == BUTTON_HOLD) {
    startCalibration();
  }
}
