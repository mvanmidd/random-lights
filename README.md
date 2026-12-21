# random-lights

WS2812B LED strip controllers on Adafruit Feather boards, built and flashed from the
command line with `arduino-cli` (no Arduino IDE). The boards run Christmas lights: 13
Christmas patterns in rotation (plus the 10 originals), a pattern button, serial
commands, battery monitoring, LED count calibration with the button, and they remember
the last chosen pattern across power-downs.

## Layout

| Path | What |
|---|---|
| `devices/<name>/` | One sketch per physical board: just its settings (pins, LED count, current limit, buttons, ...) |
| `lib/Lights/` | The shared firmware all devices run (header-only Arduino library) |
| `flash.sh` | Compile + upload: `./flash.sh <name>` |
| `monitor.sh`, `send.sh` | Read serial; send a serial command |
| `inventory.md`, `inventory.sh` | Which physical board is which (by USB serial number) |
| `tools/` | Debugging sketches (`diag/`: pin 12 + VBAT check on the M0; `neotest/`: NeoPixel-only strip test; `colororder/`: find a strip's color order) |
| `docs/hardware-notes.md` | Per-board notes and what we learned bringing them up |
| `feather-esp32s2-ws2812b/` | The original ESP32-S2 project (separate, older code; its own scripts) |

| Device | Board | Setup |
|---|---|---|
| `m4-teddy-tree` | Feather M4 Express | 130 LEDs, 5A wall adapter, button on pin 6; in a kid's room |
| `m0` | Feather M0 Basic Proto | 100 LEDs, 1A, battery box (2000mAh), button on pin 6 |
| `esp32s3-christmas` | Feather ESP32-S3 (No PSRAM) | 140 LEDs, 4A dedicated 5V supply, battery attached |
| `s2-black-white` | Feather ESP32-S2 | 100 LEDs, 5A wall adapter, button on pin 6, no battery |

One-time setup: `brew install arduino-cli`, then install the cores (`adafruit:samd`,
`esp32:esp32`) and libraries (FastLED, Adafruit NeoPixel, Adafruit MAX1704X,
FlashStorage) with `arduino-cli core install` / `lib install`.

## Use

```sh
./flash.sh m4-teddy-tree        # compile + upload a device (waits up to 60s for the board)
REMEMBER_PATTERN=0 ./flash.sh m4-teddy-tree   # same, without remembering the pattern
COMPILE_ONLY=1 ./flash.sh m0        # just build
./send.sh x                     # rotate the Christmas patterns (default at boot, 30s each)
./send.sh K                     # hold one Christmas pattern (A-M)
./send.sh 3                     # hold original pattern 0-9
./send.sh a                     # cycle all 23 patterns, 10s each
./send.sh '?'                   # device name, settings, current pattern
./send.sh r                     # reboot (e.g. to check what's restored)
./send.sh b                     # battery now ('h' = history CSV, 'c' = clear history)
./send.sh k                     # calibrate the LED count ('p' = press, 'l' = forget the count)
./monitor.sh 15                 # watch serial for 15s (battery prints every 10s on USB)
```

`flash.sh` reads the board type from the device sketch and only picks a connected board
of that type. If the board isn't on USB or a sketch crashed it, put it in its bootloader
and run `flash.sh` again: on the M0/M4 double-tap RESET; on the ESP32-S2/S3 hold BOOT, tap
RESET, release BOOT. `WAIT_SECS=600 ./flash.sh ...` waits longer for you to plug it in.
`monitor.sh`/`send.sh` use the first USB serial port; with several boards plugged in, set
`PORT=/dev/cu.usbmodemXXXX`.

## Configuring a device

A device sketch is a list of `#define`s followed by `#include <Lights.h>`, e.g.
`devices/m4-teddy-tree/m4-teddy-tree.ino`:

```cpp
#define DEVICE_NAME "m4-teddy-tree"
#define LIGHTS_BOARD FEATHER_M4
#define STRIP_DATA_PIN 12
#define STRIP_LEDS 130
#define STRIP_MILLIAMPS 5000
#define NEXT_BUTTON_PIN 6
#define STRIP_BATTERY_CUTOFF 0
#include <Lights.h>

void setup() { lightsSetup(); }
void loop() { lightsLoop(); }
```

Every setting, with its default, is in `lib/Lights/src/LightsConfig.h`. The main ones:

| Setting | Default | Meaning |
|---|---|---|
| `LIGHTS_BOARD` | required | `FEATHER_M0`, `FEATHER_M4`, `FEATHER_ESP32S2` or `FEATHER_ESP32S3`. Also picks the compiler target and upload method in `flash.sh`; a mismatch is a compile error |
| `STRIP_DATA_PIN` | required | Strip data pin (silkscreen number) |
| `STRIP_LEDS` | required | Number of LEDs, until calibrated (see below) |
| `STRIP_MAX_LEDS` | 300 | Longest strip calibration can measure (sets the buffer size) |
| `STRIP_MILLIAMPS` | required | Current budget; LEDs dim automatically to stay under it |
| `STRIP_BRIGHTNESS` / `STRIP_SPARSE_BRIGHTNESS` | 64 / 255 | Brightness for dense patterns / mostly-dark ones (trains) |
| `STRIP_COLOR_ORDER` | `NEO_GRB` | NeoPixel color order, e.g. `NEO_BGR`. If colors are wrong, flash `tools/colororder` to find it |
| `NEXT_BUTTON_PIN` | none | Button: short press = next pattern (see Buttons) |
| `PREV_BUTTON_PIN` | none | Optional second button: short press = previous pattern |
| `CALIBRATE_HOLD_MS` | 3000 | Hold a button this long to calibrate the LED count; 0 = off |
| `BUTTON_WIRING` | `BUTTON_TO_3V` | Buttons wired to 3V (internal pull-down) or `BUTTON_TO_GND` (pull-up). No resistor needed either way |
| `STATUS_LED_PIN` | 13 | Battery-level blinks; `PIN_NONE` to disable |
| `BATTERY_MONITOR` | by board | `BATTERY_VBAT` (M0/M4: VBAT divider on `BATTERY_VBAT_PIN`), `BATTERY_GAUGE` (ESP32-S2/S3 fuel gauge), `BATTERY_NONE` |
| `STRIP_BATTERY_CUTOFF` | 1 | Turn the strip off when the battery runs low (only if the strip runs from the battery) |
| `REMEMBER_PATTERN` | 1 | Restore the last chosen pattern at power-up (`REMEMBER_PATTERN=0 ./flash.sh` overrides) |
| `XMAS_CYCLE_MS` | 30000 | Time per pattern in the Christmas rotation |
| `DEVICE_NAME` | "(unnamed)" | Shown at boot and by `?`; match `inventory.md` |

Pin clashes (a button on the data pin, anything on the M0's pin 9 battery sense) are
caught at compile time.

**New board:** copy a device folder to `devices/<new-name>/`, rename the `.ino` to
`<new-name>.ino` (Arduino requires the names to match), edit the settings, `./flash.sh
<new-name>`, and add it to `inventory.md`.

## Buttons

Wire a pushbutton from the button pin to 3V (or to GND with `BUTTON_WIRING
BUTTON_TO_GND`). Never make a button pin an output: a press would short it.

- **Short press:** next pattern in the current set (previous, on `PREV_BUTTON_PIN`), and
  stop rotating.
- **Hold 1s, then release:** resume rotating that set. (It acts on release, so it can
  tell this apart from the 3s hold.)
- **Hold 3s:** calibrate the LED count (below). The first 10 LEDs start flashing; let go.

## Calibrating the LED count

Measures how many LEDs the strip actually has, so the patterns fit it, without
reflashing. The count replaces `STRIP_LEDS` until it's forgotten.

1. Hold the button 3s. The first 10 LEDs flash: let go.
2. Press within 4s to start. With no press, it goes back to the patterns unchanged.
3. **Coarse pass:** a block of 5 white LEDs steps down the strip at 10 LEDs/s. Press
   when the last LED on the strip lights.
4. The block where you stopped blinks amber for 3s.
5. **Fine pass:** one white LED steps along at 3 LEDs/s, starting 10 LEDs before the
   end of that block. Press when the last LED lights.
6. The measured strip glows dim green with its last LED white for 2s. Then the count is
   saved and the patterns resume.

Holding the button 1s during calibration cancels it (the first 10 LEDs blink red and the
old count stays). So does a pass running past `STRIP_MAX_LEDS` (300) with no press.
Presses are timed from when the contact closes. Pressing a bit late can only add LEDs
past the real end, which is harmless; if the last LEDs stay dark, the count is short,
so calibrate again.

`./send.sh '?'` shows the count and whether it's calibrated. **Flashing new firmware
forgets it**, and so does `./send.sh l`. On the M0/M4, the storage is part of the
program image, so every upload clears it. The ESP32-S2/S3 store it with a firmware ID and
ignores it once the firmware changes. Over serial, `k` starts calibration and `p` acts as
a press, for a board without a button.

## Patterns

| Key | Pattern |
|---|---|
| `0`–`9` | Originals from the ESP32-S2 sketch: candle, solid white, pastel bands, rotating bar, chaser, color check (R, G, B), rainbow, comet, sparkle, breathe |
| `A` | Twinkling colored bulbs: red, green, gold, blue and warm white repeating, each glowing on its own |
| `B` | Candy cane: soft-edged red and white stripes drifting down the strip |
| `C` | Snowfall: cool white flakes glinting on midnight blue |
| `D` | Red/green swap: pairs alternate red and green, dimming and trading colors every ~1.5s |
| `E` | Gold with ornaments: warm gold shimmer with red and green glints |
| `F` | Green and white stripes, moving up |
| `G` | Red and green stripes, moving down |
| `H` | Icy blue and white stripes, moving up (a bit faster) |
| `I` | Red trains with warm-white headlights, moving up |
| `J` | Green trains with gold headlights, moving down |
| `K` | Two-way trains: red going up, green going down, passing through each other |
| `L` | Colorful trains: a parade of red, green, gold and blue trains with white headlights, moving up |
| `M` | Candy cane shuttle: one red-and-white train with a gold headlight rides to the far end, slows into the "station", and comes back |

"Up" means toward the far end of the strip (higher LED numbers), "down" toward the
board. The stripes and trains were added because the son loves `B` as "trains going up
and down the tree". Trains leave most LEDs dark, so they run at `STRIP_SPARSE_BRIGHTNESS`
and the current limit decides how bright they really get. Train length, spacing, speed
(tenths of an LED per second) and colors are the arguments to `addTrains()` and
`stripes()` in each pattern function in `lib/Lights/src/patterns.h`. New Christmas
patterns go at the end of `patterns[]`: they join the rotation and get the next letter.

## Remembering the pattern (`REMEMBER_PATTERN`)

On by default. The last choice made with a button or serial (a fixed pattern, or
rotating) is restored at power-up. It's saved only when someone chooses, never on the
automatic rotation, and only 5s after the last choice, so tapping through patterns costs
one flash write; it skips the write if nothing changed.

- M0/M4: stored in the chip's program flash (FlashStorage). **Reflashing clears it.**
  The calibrated LED count is stored the same way, separately.
- ESP32-S2/S3: stored in NVS (Preferences), which survives reflashing.

## Battery

- M0/M4: no fuel gauge; charge % is estimated from the VBAT voltage with a typical LiPo
  curve (reads low under LED load, near 100% while charging). USB connected = the host's
  1ms USB frames are arriving (a sleeping host looks "unplugged").
- ESP32-S2/S3: onboard fuel gauge (LC709203F or MAX17048). The LC709203F is only found
  with a battery attached; the MAX17048 also answers without one, reading the charger's
  output (~4.2V, meaningless %). USB state from the USB core's mount/suspend events.
- Red LED every 3s: 3 blinks > 60%, 2 > 25%, 1 below. On USB it's inverted.
- Serial output is skipped while off USB (writes would stall). Readings are logged to
  RAM once a minute (12 hours): run `./send.sh h` **before reflashing** after a battery
  test, since flashing clears it.
- Low-battery cutoff (`STRIP_BATTERY_CUTOFF`): three readings in a row below 3.5V on
  battery turn the strip off; it comes back above 3.6V or on USB.

## Inventory

`inventory.md` lists every board by its USB serial number (fixed in the chip): name
(matching a label on the board), power source, LED count and which device folder it
runs. `./inventory.sh` lists the connected Feathers and looks each one up, or prints the
serial to add for a board that isn't listed yet.
