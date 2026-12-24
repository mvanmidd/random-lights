// ESP32 Feathers: USB connection state, saved settings, reboot. The ESP32-S2 and S3 have
// native USB; the original ESP32 (HUZZAH32) talks to USB through a serial chip.

#pragma once

#include <Preferences.h>

// ---- USB connection ----
#if defined(CONFIG_IDF_TARGET_ESP32)
// The serial chip hides whether a host is there, and writes to the UART never stall, so
// it always counts as connected (and the low-battery cutoff can't be used: LightsConfig.h).
const bool usbConnected = true;
void beginUsb() {}
void updateUsb() {}
#else
#include <USB.h>

// No VBUS sense pin on this board; unplugging shows up as a bus suspend.
volatile bool usbConnected = false;

void onUsbEvent(void *, esp_event_base_t, int32_t id, void *) {
  if (id == ARDUINO_USB_STARTED_EVENT || id == ARDUINO_USB_RESUME_EVENT) usbConnected = true;
  if (id == ARDUINO_USB_STOPPED_EVENT || id == ARDUINO_USB_SUSPEND_EVENT) usbConnected = false;
}

// Call before Serial.begin(), to catch the USB events.
void beginUsb() {
  USB.onEvent(onUsbEvent);
  usbConnected = (bool)USB;  // USB may already be up (CDC on boot) before events are hooked
}

void updateUsb() {}  // usbConnected is kept current by onUsbEvent
#endif

// ---- Saved settings ----
// DEFINE_SAVED(name, Type) declares `name` with name.read() / name.write(value), stored in
// NVS (ESP32 Preferences) under the key "name" (15 characters at most). Unlike the
// SAMD boards' flash storage, NVS survives reflashing.
template <class T>
class SavedSlot {
 public:
  explicit SavedSlot(const char *key) : key_(key) {}

  T read() {
    T value;
    memset(&value, 0, sizeof(value));
    Preferences prefs;
    prefs.begin("lights", true);
    prefs.getBytes(key_, &value, sizeof(value));
    prefs.end();
    return value;
  }

  void write(const T &value) {
    Preferences prefs;
    prefs.begin("lights", false);
    prefs.putBytes(key_, &value, sizeof(value));
    prefs.end();
  }

 private:
  const char *key_;
};
#define DEFINE_SAVED(name, Type) SavedSlot<Type> name(#name)

// Identifies the firmware, for settings that should be forgotten when new firmware is
// flashed (the LED count calibration): NVS survives reflashing, so those settings store
// this and are ignored if it changes. It's the start of the running app image's MD5, so
// any change to the code gives a new ID (computed once; takes a moment at boot).
uint32_t firmwareId() {
  static uint32_t id = strtoul(ESP.getSketchMD5().substring(0, 8).c_str(), nullptr, 16);
  return id;
}

void rebootBoard() {
  ESP.restart();
}
