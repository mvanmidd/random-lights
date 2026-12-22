// LED count calibration: measures how many LEDs a strip has, using its button, and saves
// the count so the patterns fit the strip (LightStrip::numLeds, strip.h). One strip at a
// time: the one whose button started it (or serial 'k' for the strip picked with 's<n>').
// The other strips carry on with their patterns, and their buttons keep working.
//
// 1. Hold a strip's button CALIBRATE_HOLD_MS (3s): its first 10 LEDs flash. Let go.
// 2. Press within 4s to start (otherwise nothing changes).
// 3. Coarse pass: a block of 5 white LEDs steps along the strip at 10 LEDs/s. Press when
//    the strip's last LED lights.
// 4. The block where you stopped blinks amber for 3s.
// 5. Fine pass: one white LED steps along at 3 LEDs/s, starting 10 LEDs before the end
//    of that block. Press when the last LED lights.
// 6. The measured strip lights dim green, with its last LED white, for 2s. Then the
//    count is saved and the patterns resume.
// Holding the button 1s during calibration cancels it. So does a pass running past
// STRIP_MAX_LEDS without a press. Cancelling blinks the first 10 LEDs red and keeps the
// old count.
//
// A press counts from when the button contact closed (not when debouncing finished).
// A late press can only add LEDs past the real end, which is harmless (patterns draw a
// little off the end). Too few would leave the last LEDs dark.
//
// Each strip's count is saved separately from the pattern choice, and used whether or not
// REMEMBER_PATTERN is on. Flashing new firmware forgets it (firmwareId(), platform_*.h),
// and so does serial 'l'. Serial 'k' starts calibration and 'p' acts as a press, for
// strips without a button.

#pragma once

const uint8_t CAL_INTRO_LEDS = 10;              // LEDs for the "calibrating" flash and cancel
const unsigned long CAL_ARM_TIMEOUT_MS = 4000;  // wait this long for the starting press
const uint8_t CAL_BLOCK = 5;                    // coarse pass: LEDs per block
const unsigned long CAL_COARSE_STEP_MS = 500;   // one block per 0.5s = 10 LEDs/s
const unsigned long CAL_PAUSE_MS = 3000;
const uint8_t CAL_FINE_BACKUP = 10;            // fine pass starts this many LEDs before
const unsigned long CAL_FINE_STEP_MS = 333;    // 3 LEDs/s
const unsigned long CAL_CONFIRM_MS = 2000;
const unsigned long CAL_CANCEL_MS = 1000;
const uint8_t CAL_BRIGHTNESS = 128;  // STRIP_MILLIAMPS still applies

static_assert(STRIP_MAX_LEDS >= CAL_INTRO_LEDS, "STRIP_MAX_LEDS is too small to calibrate");

// ---- Saved count ----

struct SavedLedCount {
  uint32_t magic;     // LED_COUNT_MAGIC when valid (storage reads as zeros when nothing's saved)
  uint32_t firmware;  // firmwareId() when saved: ignored after flashing new firmware
  uint16_t count;
};
// All strips' counts in one record. With one strip, the same layout as before
// multi-strip support (though a reflash forgets the count anyway).
struct SavedLedCounts {
  SavedLedCount strip[STRIP_COUNT];
};
const uint32_t LED_COUNT_MAGIC = 0x1EDC0047;
DEFINE_SAVED(ledCount, SavedLedCounts);

// Sets each strip's numLeds from its saved count, or its STRIP<n>_LEDS if there's none
// (call before beginStrips()).
void loadLedCounts() {
  SavedLedCounts all = ledCount.read();
  for (LightStrip &s : strips) {
    const SavedLedCount &c = all.strip[s.number - 1];
    s.calibrated = c.magic == LED_COUNT_MAGIC && c.firmware == firmwareId() && c.count >= 1 &&
                   c.count <= STRIP_MAX_LEDS;
    s.numLeds = s.calibrated ? c.count : s.defaultLeds;
  }
}

void saveLedCount(LightStrip &s, uint16_t n) {
  SavedLedCounts all = ledCount.read();
  SavedLedCount &old = all.strip[s.number - 1];
  SavedLedCount c = {LED_COUNT_MAGIC, firmwareId(), n};
  if (old.magic != c.magic || old.firmware != c.firmware || old.count != c.count) {
    old = c;
    ledCount.write(all);
  }
  s.numLeds = n;
  s.calibrated = true;
}

// ---- Calibration steps ----

enum CalStep { CAL_OFF, CAL_ARMED, CAL_COARSE, CAL_PAUSE, CAL_FINE, CAL_CONFIRM, CAL_CANCELLED };
CalStep calStep = CAL_OFF;
LightStrip *calStrip = nullptr;  // the strip being calibrated
unsigned long calStepAt = 0;  // when the step started (CAL_ARMED: when the button was last down)
uint16_t calCoarse = 0;       // coarse count: the end of the block that was lit at the press
uint16_t calResult = 0;       // fine count: the LED lit at the press, plus one
bool calSerialPress = false;  // serial 'p'
bool calPressHeld = false;    // a press made during calibration is still down...
unsigned long calPressAt = 0;  // ...since this time

bool calibrating() {
  return calStep != CAL_OFF;
}

bool calibrating(const LightStrip &s) {
  return calibrating() && calStrip == &s;
}

void calLog(const char *msg, int n = -1) {
  if (!usbConnected) return;
  Serial.print("calibrate");
  if (STRIP_COUNT > 1 && calStrip) {
    Serial.print(" strip ");
    Serial.print(calStrip->number);
  }
  Serial.print(": ");
  Serial.print(msg);
  if (n >= 0) Serial.print(n);
  Serial.println();
}

void calGoTo(CalStep step, unsigned long at) {
  calStep = step;
  calStepAt = at;
}

void startCalibration(LightStrip &s) {
  if (calibrating()) {
    if (calStrip != &s && usbConnected) {
      printStripPrefix(s);
      Serial.println("can't calibrate: another strip is calibrating");
    }
    return;
  }
  calStrip = &s;
  calGoTo(CAL_ARMED, millis());
  calPressHeld = calSerialPress = false;
  calLog("press the button within 4s to start");
}

void calibrationPress() {
  if (calibrating()) calSerialPress = true;
  else if (usbConnected) Serial.println("not calibrating ('k' starts)");
}

void endCalibration() {
  LightStrip &s = *calStrip;
  calStep = CAL_OFF;
  calStrip = nullptr;
  fill_solid(s.leds, STRIP_MAX_LEDS, CRGB::Black);
  setStripLength(s, s.numLeds);
  selectPattern(s, s.current);  // restart the current pattern on a clean buffer
}

void cancelCalibration(const char *why) {
  calLog(why);
  calGoTo(CAL_CANCELLED, millis());
}

// Forgets the strip's calibrated count: back to its STRIP<n>_LEDS.
void forgetLedCount(LightStrip &s) {
  SavedLedCounts all = ledCount.read();
  if (all.strip[s.number - 1].magic != 0) {
    all.strip[s.number - 1] = {0, 0, 0};
    ledCount.write(all);
  }
  s.numLeds = s.defaultLeds;
  s.calibrated = false;
  if (!calibrating(s)) setStripLength(s, s.numLeds);
  if (!usbConnected) return;
  printStripPrefix(s);
  Serial.println("calibration forgotten: using the configured LED count");
}

// Time from the step's start to `at` (0 if `at` is earlier: a press whose contact closed
// just before the step began).
unsigned long calElapsed(unsigned long at) {
  return (long)(at - calStepAt) > 0 ? at - calStepAt : 0;
}

uint16_t calFineStart() {
  return calCoarse > CAL_FINE_BACKUP ? calCoarse - CAL_FINE_BACKUP : 0;
}

// Runs instead of the calibrating strip's pattern: reads its buttons, advances the steps,
// and draws into its LEDs (showStrips() sends them).
void calibrationLoop() {
  LightStrip &s = *calStrip;
  unsigned long now = millis();
  bool pressed = calSerialPress;
  unsigned long pressAt = now;
  calSerialPress = false;
  Button *buttons[] = {&s.next, &s.prev};
  for (Button *b : buttons) {
    if (b->update() == BUTTON_DOWN) {
      pressed = true;
      pressAt = b->pressedAt();
      b->ignoreRelease();  // its release mustn't act as a pattern press after calibration
    }
  }
  bool anyDown = s.next.isDown() || s.prev.isDown();

  // Holding a press made during calibration cancels (the hold that started it doesn't).
  if (pressed && anyDown) {
    calPressHeld = true;
    calPressAt = pressAt;
  }
  if (!anyDown) calPressHeld = false;
  if (calPressHeld && now - calPressAt >= BUTTON_LONG_PRESS_MS && calStep != CAL_CANCELLED) {
    calPressHeld = pressed = false;
    cancelCalibration("cancelled, LED count unchanged");
  }

  // Advance.
  switch (calStep) {
    case CAL_ARMED:
      if (pressed) {
        calGoTo(CAL_COARSE, pressAt);
        calLog("coarse pass: press when the last LED lights");
      } else if (anyDown) {
        calStepAt = now;  // the timeout counts from letting go
      } else if (now - calStepAt >= CAL_ARM_TIMEOUT_MS) {
        calLog("no press, LED count unchanged");
        endCalibration();
        return;
      }
      break;
    case CAL_COARSE: {
      unsigned long steps = calElapsed(pressed ? pressAt : now) / CAL_COARSE_STEP_MS;
      if (pressed) {
        unsigned long end = (steps + 1) * CAL_BLOCK;
        calCoarse = end < STRIP_MAX_LEDS ? end : STRIP_MAX_LEDS;
        calGoTo(CAL_PAUSE, now);
        calLog("coarse count ", calCoarse);
      } else if (steps * CAL_BLOCK >= STRIP_MAX_LEDS) {
        cancelCalibration("no press before STRIP_MAX_LEDS, cancelled");
      }
      break;
    }
    case CAL_PAUSE:
      if (now - calStepAt >= CAL_PAUSE_MS) {
        calGoTo(CAL_FINE, now);
        calLog("fine pass: press when the last LED lights");
      }
      break;
    case CAL_FINE: {
      unsigned long i = calFineStart() + calElapsed(pressed ? pressAt : now) / CAL_FINE_STEP_MS;
      if (pressed) {
        calResult = i + 1 < STRIP_MAX_LEDS ? i + 1 : STRIP_MAX_LEDS;
        calGoTo(CAL_CONFIRM, now);
        calLog("LED count ", calResult);
      } else if (i >= STRIP_MAX_LEDS) {
        cancelCalibration("no press before STRIP_MAX_LEDS, cancelled");
      }
      break;
    }
    case CAL_CONFIRM:
      if (now - calStepAt >= CAL_CONFIRM_MS) {
        saveLedCount(s, calResult);
        calLog("saved LED count ", s.numLeds);
        endCalibration();
        return;
      }
      break;
    case CAL_CANCELLED:
      if (now - calStepAt >= CAL_CANCEL_MS) {
        endCalibration();
        return;
      }
      break;
    case CAL_OFF:
      return;
  }

  // Draw. span = how many LEDs to send: just past the furthest one lit.
  unsigned long t = now - calStepAt;
  uint16_t span = CAL_INTRO_LEDS;
  fill_solid(s.leds, STRIP_MAX_LEDS, CRGB::Black);
  switch (calStep) {
    case CAL_ARMED:  // rainbow strobe: neighbors alternate on and off, hues sweeping
      for (uint8_t i = 0; i < CAL_INTRO_LEDS; i++) {
        if ((now / 90 + i) % 2) s.leds[i] = CHSV(now / 4 + i * 25, 255, 255);
      }
      break;
    case CAL_COARSE: {
      unsigned long start = calElapsed(now) / CAL_COARSE_STEP_MS * CAL_BLOCK;
      if (start >= STRIP_MAX_LEDS) break;
      span = start + CAL_BLOCK < STRIP_MAX_LEDS ? start + CAL_BLOCK : STRIP_MAX_LEDS;
      fill_solid(s.leds + start, span - start, CRGB::White);
      break;
    }
    case CAL_PAUSE: {
      uint16_t start = calCoarse > CAL_BLOCK ? calCoarse - CAL_BLOCK : 0;
      span = calCoarse;
      if (t / 250 % 2 == 0) fill_solid(s.leds + start, calCoarse - start, CRGB(255, 120, 0));
      break;
    }
    case CAL_FINE: {
      unsigned long i = calFineStart() + t / CAL_FINE_STEP_MS;
      if (i >= STRIP_MAX_LEDS) break;
      s.leds[i] = CRGB::White;
      span = i + 1;
      break;
    }
    case CAL_CONFIRM:
      span = calResult;
      fill_solid(s.leds, calResult, CRGB(0, 60, 0));
      s.leds[calResult - 1] = CRGB::White;
      break;
    case CAL_CANCELLED:
      if (t / 200 % 2 == 0) fill_solid(s.leds, CAL_INTRO_LEDS, CRGB::Red);
      break;
    case CAL_OFF:
      break;
  }
  setStripLength(s, span);
  s.brightness = CAL_BRIGHTNESS;
}
