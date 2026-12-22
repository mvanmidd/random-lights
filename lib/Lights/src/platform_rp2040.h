// RP2040 Feathers (Earle Philhower's arduino-pico core): USB connection state, saved
// settings, reboot.

#pragma once

#include <EEPROM.h>
#include <tusb.h>

// ---- USB connection ----
// Mounted by a host and not suspended. (Serial writes with no host listening return
// right away on this core, so this only decides whether to bother printing.)
bool usbConnected = false;

void beginUsb() {}

void updateUsb() {
  usbConnected = tud_ready();
}

// ---- Saved settings ----
// DEFINE_SAVED(name, Type) declares `name` with name.read() / name.write(value), stored in
// the core's emulated EEPROM: one 4KB flash sector after the program. Uploading a UF2
// rewrites only the program, so like the ESP32s' NVS (and unlike the SAMD boards),
// saved settings survive reflashing.
//
// Each slot gets the next free spot in the sector, in the order they're declared, behind
// a 4-byte tag made from its name and size. If the tag doesn't match (nothing saved yet:
// erased flash reads 0xFF; or a firmware change moved the slots around), read() gives
// all zeros, as on the other boards.
const size_t SAVED_BYTES = 4096;

inline void beginSaved() {
  static bool begun = false;
  if (!begun) EEPROM.begin(SAVED_BYTES);
  begun = true;
}

inline size_t &savedNextOffset() {
  static size_t next = 0;
  return next;
}

template <class T>
class SavedSlot {
 public:
  explicit SavedSlot(const char *key) : offset_(savedNextOffset()) {
    uint32_t h = 2166136261u;  // FNV-1a of the name, mixed with the size
    for (const char *p = key; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
    tag_ = h ^ (uint32_t)sizeof(T) * 2654435761u;
    savedNextOffset() += sizeof(tag_) + sizeof(T);
  }

  T read() {
    T value;
    memset(&value, 0, sizeof(value));
    if (offset_ + sizeof(tag_) + sizeof(T) > SAVED_BYTES) return value;
    beginSaved();
    uint32_t tag;
    EEPROM.get(offset_, tag);
    if (tag == tag_) EEPROM.get(offset_ + sizeof(tag_), value);
    return value;
  }

  void write(const T &value) {
    if (offset_ + sizeof(tag_) + sizeof(T) > SAVED_BYTES) return;
    beginSaved();
    EEPROM.put(offset_, tag_);
    EEPROM.put(offset_ + sizeof(tag_), value);
    EEPROM.commit();  // erases and rewrites the sector (pauses everything for a few ms)
  }

 private:
  size_t offset_;
  uint32_t tag_;
};
#define DEFINE_SAVED(name, Type) SavedSlot<Type> name(#name)

// Identifies the firmware, for settings that should be forgotten when new firmware is
// flashed (the LED count calibration), since saved settings survive reflashing: a hash
// of the program image in flash, so any change to the code gives a new ID (computed once
// at boot, a few ms).
extern "C" uint8_t __flash_binary_start, __flash_binary_end;
uint32_t firmwareId() {
  static uint32_t id = 0;
  if (id == 0) {
    uint32_t h = 2166136261u;
    for (const uint8_t *p = &__flash_binary_start; p < &__flash_binary_end; p++) h = (h ^ *p) * 16777619u;
    id = h ? h : 1;
  }
  return id;
}

void rebootBoard() {
  rp2040.reboot();
}
