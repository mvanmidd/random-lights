// Pattern selection and rotation (per strip), the battery monitor and low-battery cutoff,
// buttons, and remembering the last choice (REMEMBER_PATTERN). Serial commands: serial.h.
//
// Each strip rotates through its own pattern set (STRIP_PATTERN_SET), or through every
// pattern after serial 'a'.
//
// Buttons (each strip has its own): short press = next (NEXT_BUTTON_PIN) or previous
// (PREV_BUTTON_PIN) pattern in what it's rotating through, which stops rotating; hold
// BUTTON_LONG_PRESS_MS = resume rotating; hold CALIBRATE_HOLD_MS = calibrate the strip's
// LED count (calibrate.h).

#pragma once

// ---- Current pattern and rotation ----

void selectPattern(LightStrip &s, uint8_t i) {
  s.current = i % NUM_PATTERNS;
  s.patternStart = millis();
  fill_solid(s.leds, STRIP_MAX_LEDS, CRGB::Black);
  if (!usbConnected) return;  // see sampleBattery()
  printStripPrefix(s);
  Serial.print("pattern ");
  Serial.print(s.current);
  Serial.print(": ");
  Serial.println(patternAt(s.current).name);
}

const PatternSet &ownSet(const LightStrip &s) {
  return PATTERN_SETS[s.patternSet];
}

// What the strip rotates through: patterns cycleFirst() .. cycleFirst() + cycleCount() - 1.
uint8_t cycleFirst(const LightStrip &s) {
  return s.cycleAll ? 0 : ownSet(s).first;
}

uint8_t cycleCount(const LightStrip &s) {
  return s.cycleAll ? NUM_PATTERNS : ownSet(s).count;
}

unsigned long cycleMs(const LightStrip &s) {
  return s.cycleAll ? CYCLE_MS : XMAS_CYCLE_MS;
}

bool inSet(const LightStrip &s, uint8_t i) {
  return i >= cycleFirst(s) && i < cycleFirst(s) + cycleCount(s);
}

// The pattern after the current one within what the strip rotates through (the first
// one if the current one was picked from outside it).
uint8_t nextInSet(const LightStrip &s) {
  if (!inSet(s, s.current)) return cycleFirst(s);
  return cycleFirst(s) + (s.current - cycleFirst(s) + 1) % cycleCount(s);
}

// The pattern before the current one within what the strip rotates through (the last
// one if the current one was picked from outside it).
uint8_t prevInSet(const LightStrip &s) {
  if (!inSet(s, s.current)) return cycleFirst(s) + cycleCount(s) - 1;
  return cycleFirst(s) + (s.current - cycleFirst(s) + cycleCount(s) - 1) % cycleCount(s);
}

void setRotation(LightStrip &s, bool all) {
  s.autoCycle = true;
  s.cycleAll = all;
}

// Starts rotating the strip's own pattern set, or every pattern.
void startRotation(LightStrip &s, bool all) {
  setRotation(s, all);
  selectPattern(s, cycleFirst(s));
  if (!usbConnected) return;
  printStripPrefix(s);
  if (all) {
    Serial.println("auto-cycle on (all patterns)");
  } else {
    Serial.print("rotating ");
    Serial.print(ownSet(s).name);
    Serial.println(" patterns");
  }
}

// Holds pattern i (stops rotating).
void holdPattern(LightStrip &s, uint8_t i) {
  s.autoCycle = false;
  selectPattern(s, i);
}

// The boot state: rotating the strip's own pattern set from the first.
void beginPatterns(LightStrip &s) {
  setRotation(s, false);
  selectPattern(s, ownSet(s).first);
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
    Serial.println(lowBattery ? "LOW BATTERY: strips off" : "battery OK: strips back on");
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
// write. Skipped if nothing changed. All strips' choices are stored in one record.

void noteChoice(LightStrip &s) {
  s.choicePending = true;
  s.choiceAt = millis();
}

#if REMEMBER_PATTERN
struct SavedChoice {
  uint32_t magic;   // SAVED_MAGIC when valid (storage reads as zeros when nothing's saved)
  uint8_t mode;     // 0 = fixed pattern, 1 = rotate the strip's own set (was: Christmas), 2 = rotate all
  uint8_t pattern;  // for mode 0
};
// With one strip, this has the same layout as the single SavedChoice that firmware
// before multi-strip support saved, so a saved choice carries over.
struct SavedChoices {
  SavedChoice strip[STRIP_COUNT];
};
const uint32_t SAVED_MAGIC = 0x58A5C001;
DEFINE_SAVED(choice, SavedChoices);

void saveChoiceIfDue(LightStrip &s) {
  if (!s.choicePending || millis() - s.choiceAt < SAVE_DELAY_MS) return;
  s.choicePending = false;
  SavedChoice c = {SAVED_MAGIC, 0, s.current};
  if (s.autoCycle) c.mode = s.cycleAll ? 2 : 1;
  SavedChoices all = choice.read();
  SavedChoice &old = all.strip[s.number - 1];
  if (old.magic == c.magic && old.mode == c.mode && (c.mode != 0 || old.pattern == c.pattern)) return;
  old = c;
  choice.write(all);
  if (!usbConnected) return;
  printStripPrefix(s);
  Serial.println("saved pattern choice");
}

void restoreChoice(LightStrip &s) {
  SavedChoice c = choice.read().strip[s.number - 1];
  if (c.magic != SAVED_MAGIC) return;
  if (c.mode == 1 || c.mode == 2) startRotation(s, c.mode == 2);
  else if (c.mode == 0 && c.pattern < NUM_PATTERNS) holdPattern(s, c.pattern);
}
#else
void saveChoiceIfDue(LightStrip &s) { s.choicePending = false; }
void restoreChoice(LightStrip &) {}
#endif

// ---- Buttons ----

void startCalibration(LightStrip &s);  // calibrate.h

void beginButtons() {
  for (LightStrip &s : strips) {
    s.next.begin();
    s.prev.begin();
  }
}

// Normal operation (calibration reads its strip's buttons itself while it runs).
void handleButtons(LightStrip &s) {
  ButtonEvent next = s.next.update(), prev = s.prev.update();
  if (next == BUTTON_SHORT || prev == BUTTON_SHORT) {
    holdPattern(s, next == BUTTON_SHORT ? nextInSet(s) : prevInSet(s));
    noteChoice(s);
  } else if (next == BUTTON_LONG || prev == BUTTON_LONG) {
    startRotation(s, s.cycleAll);
    noteChoice(s);
  } else if (next == BUTTON_HOLD || prev == BUTTON_HOLD) {
    startCalibration(s);
  }
}
