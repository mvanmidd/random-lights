// A debounced button, wired as BUTTON_WIRING says. Each strip has a "next" button and an
// optional "previous" button (strip.h); controls.h and calibrate.h act on their events.

#pragma once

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

  int pin() const { return pin_; }
  bool isDown() const { return pressed_; }
  unsigned long pressedAt() const { return pressedAt_; }

 private:
  int pin_;
  bool lastRaw_ = false, pressed_ = false, holdFired_ = false;
  unsigned long changedAt_ = 0, pressedAt_ = 0;
};
