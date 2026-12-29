// Every setting a device sketch can #define before `#include <Lights.h>`, with its
// default. Required: LIGHTS_BOARD, STRIP_DATA_PIN, STRIP_LEDS, STRIP_MILLIAMPS. Everything else is
// optional. A pin set to PIN_NONE (or left undefined, for the optional ones) isn't used.

#pragma once

#define PIN_NONE -1

// ---- Board ----
// LIGHTS_BOARD also tells ../../../flash.sh which compiler target and upload method to use
// (it reads the `#define LIGHTS_BOARD` line from the device sketch).
#define FEATHER_M0 1       // Adafruit Feather M0 (Basic Proto etc.), SAMD21
#define FEATHER_M4 2       // Adafruit Feather M4 Express, SAMD51
#define FEATHER_ESP32S3 3  // Adafruit Feather ESP32-S3 (No PSRAM)
#define FEATHER_ESP32S2 4  // Adafruit Feather ESP32-S2
#define FEATHER_RP2040 5   // Adafruit Feather RP2040 (arduino-pico core)
#define FEATHER_ESP32 6    // Adafruit HUZZAH32 ESP32 Feather (the original ESP32; USB through a CP2104)

#ifndef LIGHTS_BOARD
#error "Set LIGHTS_BOARD in the device sketch: FEATHER_M0, FEATHER_M4, FEATHER_ESP32S2, FEATHER_ESP32S3, FEATHER_RP2040 or FEATHER_ESP32"
#elif LIGHTS_BOARD == FEATHER_M0
#ifndef ADAFRUIT_FEATHER_M0
#error "LIGHTS_BOARD is FEATHER_M0, but this build targets a different board"
#endif
#define LIGHTS_BOARD_NAME "Feather M0"
#elif LIGHTS_BOARD == FEATHER_M4
#ifndef ADAFRUIT_FEATHER_M4_EXPRESS
#error "LIGHTS_BOARD is FEATHER_M4, but this build targets a different board"
#endif
#define LIGHTS_BOARD_NAME "Feather M4 Express"
#elif LIGHTS_BOARD == FEATHER_ESP32S3
#ifndef ARDUINO_ADAFRUIT_FEATHER_ESP32S3_NOPSRAM
#error "LIGHTS_BOARD is FEATHER_ESP32S3, but this build targets a different board"
#endif
#define LIGHTS_BOARD_NAME "Feather ESP32-S3"
#elif LIGHTS_BOARD == FEATHER_ESP32S2
#ifndef ARDUINO_ADAFRUIT_FEATHER_ESP32S2
#error "LIGHTS_BOARD is FEATHER_ESP32S2, but this build targets a different board"
#endif
#define LIGHTS_BOARD_NAME "Feather ESP32-S2"
#elif LIGHTS_BOARD == FEATHER_RP2040
#ifndef ARDUINO_ADAFRUIT_FEATHER_RP2040
#error "LIGHTS_BOARD is FEATHER_RP2040, but this build targets a different board"
#endif
#define LIGHTS_BOARD_NAME "Feather RP2040"
#elif LIGHTS_BOARD == FEATHER_ESP32
#ifndef ARDUINO_FEATHER_ESP32
#error "LIGHTS_BOARD is FEATHER_ESP32, but this build targets a different board"
#endif
#define LIGHTS_BOARD_NAME "HUZZAH32 ESP32 Feather"
#else
#error "Unknown LIGHTS_BOARD"
#endif

#ifndef DEVICE_NAME
#define DEVICE_NAME "(unnamed)"  // shown at boot and by '?'; match ~/src/feather-inventory
#endif

// ---- Strip ----
#ifndef STRIP_DATA_PIN
#error "Set STRIP_DATA_PIN (the strip's data pin, by silkscreen number)"
#endif
#ifndef STRIP_LEDS
#error "Set STRIP_LEDS (how many LEDs the strip has; a calibrated count replaces it, see below)"
#endif
#ifndef STRIP_MAX_LEDS
#define STRIP_MAX_LEDS 300  // longest strip calibration can measure (sets the LED buffer size)
#endif
#ifndef STRIP_MILLIAMPS
#error "Set STRIP_MILLIAMPS (the current budget for all strips together; LEDs dim to stay under it)"
#endif
#ifndef STRIP_COLOR_ORDER
#define STRIP_COLOR_ORDER NEO_GRB  // Adafruit_NeoPixel color order (WS2812B: GRB).
#endif                             // If colors come out wrong, find the order with tools/colororder
#ifndef STRIP_BRIGHTNESS
#define STRIP_BRIGHTNESS 64  // dense patterns; STRIP_MILLIAMPS may dim them further
#endif
#ifndef STRIP_SPARSE_BRIGHTNESS
#define STRIP_SPARSE_BRIGHTNESS 255  // mostly-dark patterns (trains): as bright as the budget allows
#endif
#ifndef STRIP_LEDS_PER_WRAP
#define STRIP_LEDS_PER_WRAP 10  // strip spiralled around a cylinder: LEDs per turn (bar patterns)
#endif

// ---- Pattern sets and rings ----
// Each strip rotates through its own pattern set (the letter keys and 'x' work within
// it; 'a' cycles every pattern). Ring patterns draw on strips made of LED rings.
#define PATTERNS_ORIGINAL 0  // the 10 original patterns
#define PATTERNS_XMAS 1      // Christmas patterns for a strip or string
#define PATTERNS_RINGS 2     // Christmas patterns for rings (STRIP_RING_LEDS each)
#define PATTERNS_MATRIX 3    // Christmas patterns for a grid (MATRIX_WIDTH x MATRIX_HEIGHT)
#define PATTERN_SET_COUNT 4
#ifndef STRIP_PATTERN_SET
#define STRIP_PATTERN_SET PATTERNS_XMAS
#endif
#ifndef STRIP_RING_LEDS
#define STRIP_RING_LEDS 12  // LEDs per ring (ring patterns only)
#endif
#ifndef STRIP_RING_START
#define STRIP_RING_START 0  // LEDs before the first ring, e.g. 1 for a sacrificial pixel. Ring
                            // patterns light them with the rings' average color, so they show
                            // the board is running even with the rings unplugged.
#endif

// Matrix patterns: for a grid of LEDs in rows, such as the NeoPixel FeatherWing (8 x 4).
// One layout for every strip on PATTERNS_MATRIX. LED 0 is the start of the first row;
// each row runs the same way (MATRIX_SERPENTINE 0) or every other row runs back
// (MATRIX_SERPENTINE 1). MATRIX_ROTATION turns the picture clockwise in 90-degree steps,
// to set which edge is "up" for snowfall, fire and text: 0 = LED 0's row at the top.
#ifndef MATRIX_WIDTH
#define MATRIX_WIDTH 8  // LEDs per row, as wired
#endif
#ifndef MATRIX_HEIGHT
#define MATRIX_HEIGHT 4  // rows
#endif
#ifndef MATRIX_SERPENTINE
#define MATRIX_SERPENTINE 0
#endif
#ifndef MATRIX_ROTATION
#define MATRIX_ROTATION 0  // 0, 90, 180 or 270
#endif
// Is the picture taller than it's wide? Then PATTERNS_MATRIX is its tall list: no text.
#if MATRIX_ROTATION == 90 || MATRIX_ROTATION == 270
#define MATRIX_TALL (MATRIX_WIDTH > MATRIX_HEIGHT)
#else
#define MATRIX_TALL (MATRIX_HEIGHT > MATRIX_WIDTH)
#endif
#ifndef MATRIX_TEXT
#define MATRIX_TEXT "MERRY CHRISTMAS"  // the scrolling text pattern, wide grids only (letters A-Z, space, !, heart: ~)
#endif

// ---- More strips ----
// Up to 4 strips, each with its own data pin, button(s), LED count (calibrated separately)
// and pattern. Strip 1 uses the settings above (STRIP_DATA_PIN, STRIP_LEDS, NEXT_BUTTON_PIN,
// PREV_BUTTON_PIN, STRIP_COLOR_ORDER, STRIP_PATTERN_SET, STRIP_RING_LEDS, STRIP_RING_START);
// strip n has the same settings prefixed STRIP<n>_. Unset, they default to strip 1's,
// except the pins (below) and STRIP<n>_RING_START (0).
// All strips share STRIP_MILLIAMPS, split in proportion to what each would draw.
//
// Strip 2 defaults to one pin below strip 1's: data STRIP_DATA_PIN - 1, button
// NEXT_BUTTON_PIN - 1 (pins 11 and 5 with strip 1 on 12 and 6). Strips 3 and 4 have no
// default pins: one lower again would put their buttons on pins 4 and 3, which are the
// I2C pins (fuel gauge) on the ESP32 Feathers and aren't on the M0/M4 headers, and strip
// 4's data on pin 9, the M0's battery sense.
#ifndef STRIP_COUNT
#define STRIP_COUNT 1
#endif
#if STRIP_COUNT < 1 || STRIP_COUNT > 4
#error "STRIP_COUNT must be 1-4"
#endif

#if STRIP_COUNT >= 2
#ifndef STRIP2_DATA_PIN
#define STRIP2_DATA_PIN (STRIP_DATA_PIN - 1)
#endif
#ifndef STRIP2_NEXT_BUTTON_PIN
#define STRIP2_NEXT_BUTTON_PIN (NEXT_BUTTON_PIN == PIN_NONE ? PIN_NONE : NEXT_BUTTON_PIN - 1)
#endif
#ifndef STRIP2_PREV_BUTTON_PIN
#define STRIP2_PREV_BUTTON_PIN PIN_NONE
#endif
#ifndef STRIP2_LEDS
#define STRIP2_LEDS STRIP_LEDS
#endif
#ifndef STRIP2_COLOR_ORDER
#define STRIP2_COLOR_ORDER STRIP_COLOR_ORDER
#endif
#ifndef STRIP2_PATTERN_SET
#define STRIP2_PATTERN_SET STRIP_PATTERN_SET
#endif
#ifndef STRIP2_RING_LEDS
#define STRIP2_RING_LEDS STRIP_RING_LEDS
#endif
#ifndef STRIP2_RING_START
#define STRIP2_RING_START 0
#endif
#endif

#if STRIP_COUNT >= 3
#if !defined(STRIP3_DATA_PIN) || !defined(STRIP3_NEXT_BUTTON_PIN)
#error "Set STRIP3_DATA_PIN and STRIP3_NEXT_BUTTON_PIN (PIN_NONE for no button): strips 3 and 4 have no default pins"
#endif
#ifndef STRIP3_PREV_BUTTON_PIN
#define STRIP3_PREV_BUTTON_PIN PIN_NONE
#endif
#ifndef STRIP3_LEDS
#define STRIP3_LEDS STRIP_LEDS
#endif
#ifndef STRIP3_COLOR_ORDER
#define STRIP3_COLOR_ORDER STRIP_COLOR_ORDER
#endif
#ifndef STRIP3_PATTERN_SET
#define STRIP3_PATTERN_SET STRIP_PATTERN_SET
#endif
#ifndef STRIP3_RING_LEDS
#define STRIP3_RING_LEDS STRIP_RING_LEDS
#endif
#ifndef STRIP3_RING_START
#define STRIP3_RING_START 0
#endif
#endif

#if STRIP_COUNT >= 4
#if !defined(STRIP4_DATA_PIN) || !defined(STRIP4_NEXT_BUTTON_PIN)
#error "Set STRIP4_DATA_PIN and STRIP4_NEXT_BUTTON_PIN (PIN_NONE for no button): strips 3 and 4 have no default pins"
#endif
#ifndef STRIP4_PREV_BUTTON_PIN
#define STRIP4_PREV_BUTTON_PIN PIN_NONE
#endif
#ifndef STRIP4_LEDS
#define STRIP4_LEDS STRIP_LEDS
#endif
#ifndef STRIP4_COLOR_ORDER
#define STRIP4_COLOR_ORDER STRIP_COLOR_ORDER
#endif
#ifndef STRIP4_PATTERN_SET
#define STRIP4_PATTERN_SET STRIP_PATTERN_SET
#endif
#ifndef STRIP4_RING_LEDS
#define STRIP4_RING_LEDS STRIP_RING_LEDS
#endif
#ifndef STRIP4_RING_START
#define STRIP4_RING_START 0
#endif
#endif

// ---- Patterns ----
#ifndef XMAS_CYCLE_MS
#define XMAS_CYCLE_MS 30000  // time per pattern when rotating a strip's own pattern set (the default)
#endif
#ifndef CYCLE_MS
#define CYCLE_MS 10000  // time per pattern when cycling all patterns ('a')
#endif
#ifndef REMEMBER_PATTERN
#define REMEMBER_PATTERN 1  // 1 = restore the last pattern chosen (button/serial) at power-up
#endif
#ifndef SAVE_DELAY_MS
#define SAVE_DELAY_MS 5000  // save a choice once it's this old (one flash write per burst of taps)
#endif

// ---- Buttons ----
// (Strip 1's pins; other strips: STRIP<n>_NEXT_BUTTON_PIN etc., see "More strips".)
// Each button is wired from its pin to 3V (BUTTON_TO_3V, internal pull-down: pressed =
// HIGH) or to GND (BUTTON_TO_GND, internal pull-up: pressed = LOW). No resistor needed.
// Never make a button pin an OUTPUT: a press would short it to the rail.
#ifndef NEXT_BUTTON_PIN
#define NEXT_BUTTON_PIN PIN_NONE  // short press = next pattern
#endif
#ifndef PREV_BUTTON_PIN
#define PREV_BUTTON_PIN PIN_NONE  // short press = previous pattern
#endif
// Either button: hold BUTTON_LONG_PRESS_MS and release = resume rotating; hold
// CALIBRATE_HOLD_MS = calibrate the LED count (see calibrate.h).
#define BUTTON_TO_3V 0
#define BUTTON_TO_GND 1
#ifndef BUTTON_WIRING
#define BUTTON_WIRING BUTTON_TO_3V
#endif
#ifndef BUTTON_DEBOUNCE_MS
#define BUTTON_DEBOUNCE_MS 30
#endif
#ifndef BUTTON_LONG_PRESS_MS
#define BUTTON_LONG_PRESS_MS 1000
#endif
#ifndef CALIBRATE_HOLD_MS
#define CALIBRATE_HOLD_MS 3000  // 0 = no calibration from the buttons (serial 'k' still works)
#endif

// ---- Status LED ----
// Blinks the battery level every 3s: 3 blinks > 60%, 2 > 25%, 1 below (inverted on USB).
#ifndef STATUS_LED_PIN
#define STATUS_LED_PIN 13  // the red LED on all of these Feathers
#endif

// ---- Battery ----
#define BATTERY_NONE 0
#define BATTERY_VBAT 1   // VBAT through the board's /2 divider into BATTERY_VBAT_PIN (M0, M4, HUZZAH32)
#define BATTERY_GAUGE 2  // LC709203F or MAX17048 fuel gauge on I2C (ESP32-S2, ESP32-S3)
#ifndef BATTERY_MONITOR
#if LIGHTS_BOARD == FEATHER_ESP32S3 || LIGHTS_BOARD == FEATHER_ESP32S2
#define BATTERY_MONITOR BATTERY_GAUGE
#elif LIGHTS_BOARD == FEATHER_RP2040
#define BATTERY_MONITOR BATTERY_NONE  // the Feather RP2040 has no VBAT sense pin
#else
#define BATTERY_MONITOR BATTERY_VBAT
#endif
#endif
#ifndef BATTERY_VBAT_PIN
#if LIGHTS_BOARD == FEATHER_M0
#define BATTERY_VBAT_PIN A7  // shares the pad with digital pin 9: keep pin 9 free
#elif LIGHTS_BOARD == FEATHER_M4
#define BATTERY_VBAT_PIN A6  // internal, no header pin
#elif LIGHTS_BOARD == FEATHER_ESP32
#define BATTERY_VBAT_PIN A13  // GPIO35, internal, no header pin
#endif
#endif
#if BATTERY_MONITOR == BATTERY_GAUGE && !(LIGHTS_BOARD == FEATHER_ESP32S2 || LIGHTS_BOARD == FEATHER_ESP32S3)
#error "BATTERY_GAUGE is only supported on the ESP32-S2 and ESP32-S3 Feathers"
#endif

// Low-battery cutoff: on battery (not USB), LOW_READINGS_TO_CUTOFF readings in a row
// below LOW_BATTERY_V turn the strip off until it recovers above RESUME_BATTERY_V.
// Turn it off (0) when the strip has its own supply rather than running from the battery.
#ifndef STRIP_BATTERY_CUTOFF
#define STRIP_BATTERY_CUTOFF 1
#endif
#if LIGHTS_BOARD == FEATHER_ESP32 && STRIP_BATTERY_CUTOFF
#error "The HUZZAH32 can't tell USB power from battery (its USB goes through a serial chip), so the low-battery cutoff can't work: set STRIP_BATTERY_CUTOFF 0"
#endif
#ifndef LOW_BATTERY_V
#define LOW_BATTERY_V 3.5
#endif
#ifndef RESUME_BATTERY_V
#define RESUME_BATTERY_V 3.6
#endif
#ifndef LOW_READINGS_TO_CUTOFF
#define LOW_READINGS_TO_CUTOFF 3  // ignore brief sag under heavy LED load
#endif
#ifndef SAMPLE_MS
#define SAMPLE_MS 10000  // battery reading interval
#endif
#ifndef LOG_MS
#define LOG_MS 60000  // battery history interval (12 hours kept in RAM)
#endif

#ifndef SERIAL_BAUD
#define SERIAL_BAUD 115200
#endif

// ---- Checks ----
static_assert(STRIP_LEDS >= 1 && STRIP_LEDS <= STRIP_MAX_LEDS, "STRIP_LEDS must be 1..STRIP_MAX_LEDS");
#if STRIP_COUNT >= 2
static_assert(STRIP2_LEDS >= 1 && STRIP2_LEDS <= STRIP_MAX_LEDS, "STRIP2_LEDS must be 1..STRIP_MAX_LEDS");
#endif
#if STRIP_COUNT >= 3
static_assert(STRIP3_LEDS >= 1 && STRIP3_LEDS <= STRIP_MAX_LEDS, "STRIP3_LEDS must be 1..STRIP_MAX_LEDS");
#endif
#if STRIP_COUNT >= 4
static_assert(STRIP4_LEDS >= 1 && STRIP4_LEDS <= STRIP_MAX_LEDS, "STRIP4_LEDS must be 1..STRIP_MAX_LEDS");
#endif
static_assert(STRIP_BRIGHTNESS >= 1 && STRIP_BRIGHTNESS <= 255 && STRIP_SPARSE_BRIGHTNESS >= 1 &&
                  STRIP_SPARSE_BRIGHTNESS <= 255,
              "STRIP_BRIGHTNESS and STRIP_SPARSE_BRIGHTNESS must be 1-255 (256 would wrap to 0: dark)");
static_assert(STRIP_MAX_LEDS <= 1000, "STRIP_MAX_LEDS above 1000 is probably a typo");
static_assert(MATRIX_WIDTH >= 1 && MATRIX_HEIGHT >= 1 && MATRIX_WIDTH * MATRIX_HEIGHT <= STRIP_MAX_LEDS,
              "MATRIX_WIDTH x MATRIX_HEIGHT must fit in STRIP_MAX_LEDS");
static_assert(MATRIX_ROTATION == 0 || MATRIX_ROTATION == 90 || MATRIX_ROTATION == 180 || MATRIX_ROTATION == 270,
              "MATRIX_ROTATION must be 0, 90, 180 or 270");
static_assert(STRIP_PATTERN_SET >= 0 && STRIP_PATTERN_SET < PATTERN_SET_COUNT, "STRIP_PATTERN_SET: use a PATTERNS_ name");
static_assert(STRIP_RING_LEDS >= 2 && STRIP_RING_LEDS <= 255, "STRIP_RING_LEDS must be 2-255");
#if STRIP_COUNT >= 2
static_assert(STRIP2_PATTERN_SET >= 0 && STRIP2_PATTERN_SET < PATTERN_SET_COUNT, "STRIP2_PATTERN_SET: use a PATTERNS_ name");
static_assert(STRIP2_RING_LEDS >= 2 && STRIP2_RING_LEDS <= 255, "STRIP2_RING_LEDS must be 2-255");
#endif
#if STRIP_COUNT >= 3
static_assert(STRIP3_PATTERN_SET >= 0 && STRIP3_PATTERN_SET < PATTERN_SET_COUNT, "STRIP3_PATTERN_SET: use a PATTERNS_ name");
static_assert(STRIP3_RING_LEDS >= 2 && STRIP3_RING_LEDS <= 255, "STRIP3_RING_LEDS must be 2-255");
#endif
#if STRIP_COUNT >= 4
static_assert(STRIP4_PATTERN_SET >= 0 && STRIP4_PATTERN_SET < PATTERN_SET_COUNT, "STRIP4_PATTERN_SET: use a PATTERNS_ name");
static_assert(STRIP4_RING_LEDS >= 2 && STRIP4_RING_LEDS <= 255, "STRIP4_RING_LEDS must be 2-255");
#endif
static_assert(CALIBRATE_HOLD_MS == 0 || CALIBRATE_HOLD_MS > BUTTON_LONG_PRESS_MS,
              "CALIBRATE_HOLD_MS must be longer than BUTTON_LONG_PRESS_MS");

// Every pin in use: no two may be the same (PIN_NONE aside).
constexpr int LIGHTS_PINS[] = {
    STATUS_LED_PIN, STRIP_DATA_PIN, NEXT_BUTTON_PIN, PREV_BUTTON_PIN,
#if STRIP_COUNT >= 2
    STRIP2_DATA_PIN, STRIP2_NEXT_BUTTON_PIN, STRIP2_PREV_BUTTON_PIN,
#endif
#if STRIP_COUNT >= 3
    STRIP3_DATA_PIN, STRIP3_NEXT_BUTTON_PIN, STRIP3_PREV_BUTTON_PIN,
#endif
#if STRIP_COUNT >= 4
    STRIP4_DATA_PIN, STRIP4_NEXT_BUTTON_PIN, STRIP4_PREV_BUTTON_PIN,
#endif
};
constexpr int LIGHTS_PIN_COUNT = sizeof(LIGHTS_PINS) / sizeof(LIGHTS_PINS[0]);
// (Single-expression recursion: the SAMD core compiles as C++11.)
constexpr bool lightsPinClash(int i = 0, int j = 1) {
  return i >= LIGHTS_PIN_COUNT ? false
         : j >= LIGHTS_PIN_COUNT ? lightsPinClash(i + 1, i + 2)
         : (LIGHTS_PINS[i] != PIN_NONE && LIGHTS_PINS[i] == LIGHTS_PINS[j]) || lightsPinClash(i, j + 1);
}
constexpr bool lightsUsesPin(int pin, int i = 0) {
  return i < LIGHTS_PIN_COUNT && (LIGHTS_PINS[i] == pin || lightsUsesPin(pin, i + 1));
}
static_assert(!lightsPinClash(), "Two settings use the same pin: strip data pins, button pins and STATUS_LED_PIN must all differ");
#if LIGHTS_BOARD == FEATHER_M0 && BATTERY_MONITOR == BATTERY_VBAT
static_assert(!lightsUsesPin(9), "Pin 9 is the M0's battery sense input (A7)");
#endif
#if BATTERY_MONITOR == BATTERY_GAUGE
static_assert(!lightsUsesPin(SDA) && !lightsUsesPin(SCL), "SDA and SCL are the fuel gauge's I2C pins");
#endif
