// SAMD21/SAMD51 Feathers (M0, M4): USB connection state, saved settings, reboot.

#pragma once

#include <FlashStorage.h>

// ---- USB connection ----
// There's no VBUS sense pin. Instead: while the board is attached to an active host,
// the host sends a start-of-frame every 1ms and the USB peripheral's frame number
// counts up. If it stops changing, USB is unplugged (or the host is asleep).
const unsigned long USB_IDLE_MS = 50;
bool usbConnected = false;

void beginUsb() {}

void updateUsb() {
  static uint16_t lastFrame = 0;
  static unsigned long lastChange = 0;
  uint16_t frame = USB->DEVICE.FNUM.bit.FNUM;
  if (frame != lastFrame) {
    lastFrame = frame;
    lastChange = millis();
  }
  usbConnected = lastChange != 0 && millis() - lastChange < USB_IDLE_MS;
}

// ---- Saved settings ----
// DEFINE_SAVED(name, Type) declares `name` with name.read() / name.write(value).
// Stored in the chip's program flash (FlashStorage; these boards have no EEPROM). It
// reads as all zeros after an upload: every reflash clears it. Each one takes a flash
// row (256 bytes on the M0, an 8KB page on the M4). Flash wears out after ~10,000
// writes to the same spot, so write only when something changed.
#define DEFINE_SAVED(name, Type) FlashStorage(name, Type)

// Identifies the firmware, for settings that should be forgotten when new firmware is
// flashed (the LED count calibration). Not needed here: FlashStorage's space is part of
// the program image, written as zeros by every upload, so a reflash clears it anyway.
uint32_t firmwareId() {
  return 0;
}

void rebootBoard() {
  NVIC_SystemReset();
}
