# random-lights

WS2812B LED strip controllers on Adafruit Feather boards, built and flashed from the
command line with `arduino-cli` (no Arduino IDE). The boards run Christmas lights: 13
Christmas patterns in rotation (plus the 10 originals, 8 for strips made of LED rings, and
10 for LED grids such as the NeoPixel FeatherWing), up to 4 strips per board, a pattern button per strip, serial commands, battery
monitoring, LED count calibration with the button, and they remember the last chosen
pattern across power-downs.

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
| `m0` | Feather M0 Basic Proto | A sacrificial pixel + four 12-LED rings on the ring patterns (49 LEDs), 1A, battery box (2000mAh), button on pin 6 |
| `esp32s3-christmas` | Feather ESP32-S3 (No PSRAM) | 140 LEDs, 4A dedicated 5V supply, battery attached |
| `s2-black-white` | Feather ESP32-S2 | Two outputs: a 100-LED strand (pin 12, button 6) and a standard GRB strip (pin 11, button 5), both on the Christmas patterns; 5A wall adapter shared, no battery |
| `huzzah32-black` | HUZZAH32 ESP32 Feather | NeoPixel FeatherWing (8 x 4 grid, data on pad 12) standing on end (4 wide x 8 tall), running the tall matrix patterns; tree topper on USB, 500mA, no buttons |
| `rp2040-green` | Feather RP2040 | Unused (the FeatherWing moved to huzzah32-black); its sketch drives the wing from the D6 pad = GPIO8 |

One-time setup: `brew install arduino-cli`, then install the cores (`adafruit:samd`,
`esp32:esp32`, and `rp2040:rp2040` from
`https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`,
added with `arduino-cli config add board_manager.additional_urls ...`) and libraries (FastLED, Adafruit NeoPixel, Adafruit MAX1704X,
FlashStorage) with `arduino-cli core install` / `lib install`.

## Use

```sh
./flash.sh m4-teddy-tree        # compile + upload a device (waits up to 60s for the board)
REMEMBER_PATTERN=0 ./flash.sh m4-teddy-tree   # same, without remembering the pattern
COMPILE_ONLY=1 ./flash.sh m0        # just build
./send.sh x                     # rotate the strip's pattern set (default at boot, 30s each)
./send.sh K                     # hold a pattern from the strip's set (Christmas: A-M; rings: A-H; matrix: A-J, or A-M on a tall grid)
./send.sh 3                     # hold original pattern 0-9
./send.sh a                     # cycle every pattern (all sets), 10s each
./send.sh '?'                   # device name, settings, current pattern
./send.sh r                     # reboot (e.g. to check what's restored)
./send.sh b                     # battery now ('h' = history CSV, 'c' = clear history)
./send.sh k                     # calibrate the LED count ('p' = press, 'l' = forget the count)
./send.sh s2K                   # several strips: send what follows to strip 2 only (s0 = all)
./monitor.sh 15                 # watch serial for 15s (battery prints every 10s on USB)
```

`flash.sh` reads the board type from the device sketch and only picks a connected board
of that type. If the board isn't on USB or a sketch crashed it, put it in its bootloader
and run `flash.sh` again: on the M0/M4 double-tap RESET; on the ESP32-S2/S3 hold BOOT, tap
RESET, release BOOT; on the RP2040 hold BOOTSEL, tap RESET, release BOOTSEL (an RPI-RP2
drive appears, and `flash.sh` copies the UF2 to it). The HUZZAH32 has no bootloader to
enter by hand: its USB serial chip resets it for every upload. Its port is
`/dev/cu.usbserial-*`, so give `monitor.sh`/`send.sh` `PORT=/dev/cu.usbserial-XXXX`. `WAIT_SECS=600 ./flash.sh ...` waits longer for you to plug it in.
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
| `LIGHTS_BOARD` | required | `FEATHER_M0`, `FEATHER_M4`, `FEATHER_ESP32S2`, `FEATHER_ESP32S3`, `FEATHER_RP2040` or `FEATHER_ESP32` (HUZZAH32). Also picks the compiler target and upload method in `flash.sh`; a mismatch is a compile error |
| `STRIP_DATA_PIN` | required | Strip data pin (silkscreen number) |
| `STRIP_LEDS` | required | Number of LEDs, until calibrated (see below) |
| `STRIP_MAX_LEDS` | 300 | Longest strip calibration can measure (sets the buffer size) |
| `STRIP_MILLIAMPS` | required | Current budget (for all strips together); LEDs dim automatically to stay under it |
| `STRIP_BRIGHTNESS` / `STRIP_SPARSE_BRIGHTNESS` | 64 / 255 | Brightness for dense patterns / mostly-dark ones (trains) |
| `STRIP_PATTERN_SET` | `PATTERNS_XMAS` | What the strip rotates through and the letters pick: `PATTERNS_XMAS`, `PATTERNS_RINGS`, `PATTERNS_MATRIX` or `PATTERNS_ORIGINAL` (see Patterns) |
| `STRIP_RING_LEDS` / `STRIP_RING_START` | 12 / 0 | For ring patterns: LEDs per ring, and LEDs before the first ring (1 for a sacrificial pixel) |
| `MATRIX_WIDTH` / `MATRIX_HEIGHT` | 8 / 4 | For matrix patterns: LEDs per row as wired, and rows (one layout for all strips) |
| `MATRIX_SERPENTINE` / `MATRIX_ROTATION` | 0 / 0 | Every other row wired backwards; how far the grid is turned clockwise (0/90/180/270) from LED 0's row on top |
| `MATRIX_TEXT` | `"MERRY CHRISTMAS"` | The scrolling text pattern's message, wide grids only (A-Z, space, `!`, `~` = heart) |
| `STRIP_COLOR_ORDER` | `NEO_GRB` | NeoPixel color order, e.g. `NEO_BGR`. If colors are wrong, flash `tools/colororder` to find it |
| `NEXT_BUTTON_PIN` | none | Button: short press = next pattern (see Buttons) |
| `PREV_BUTTON_PIN` | none | Optional second button: short press = previous pattern |
| `CALIBRATE_HOLD_MS` | 3000 | Hold a button this long to calibrate the LED count; 0 = off |
| `BUTTON_WIRING` | `BUTTON_TO_3V` | Buttons wired to 3V (internal pull-down) or `BUTTON_TO_GND` (pull-up). No resistor needed either way |
| `STATUS_LED_PIN` | 13 | Battery-level blinks; `PIN_NONE` to disable |
| `BATTERY_MONITOR` | by board | `BATTERY_VBAT` (M0/M4/HUZZAH32: VBAT divider on `BATTERY_VBAT_PIN`), `BATTERY_GAUGE` (ESP32-S2/S3 fuel gauge), `BATTERY_NONE` (RP2040: no VBAT sense) |
| `STRIP_BATTERY_CUTOFF` | 1 | Turn the strip off when the battery runs low (only if the strip runs from the battery) |
| `STRIP_COUNT` | 1 | Number of strips, 1-4 (see Several strips) |
| `REMEMBER_PATTERN` | 1 | Restore the last chosen pattern at power-up (`REMEMBER_PATTERN=0 ./flash.sh` overrides) |
| `XMAS_CYCLE_MS` | 30000 | Time per pattern in the Christmas rotation |
| `DEVICE_NAME` | "(unnamed)" | Shown at boot and by `?`; match `inventory.md` |

Pin clashes (two settings on the same pin, anything on the M0's pin 9 battery sense or
the ESP32 fuel gauge's SDA/SCL) are caught at compile time.

**New board:** copy a device folder to `devices/<new-name>/`, rename the `.ino` to
`<new-name>.ino` (Arduino requires the names to match), edit the settings, `./flash.sh
<new-name>`, and add it to `inventory.md`.

## Several strips (`STRIP_COUNT`)

A board can drive up to 4 strips. Each has its own data pin, button, LED count (calibrated
separately) and pattern. Strip 1 uses the settings above; strip n has the same settings
with a `STRIP<n>_` prefix: `STRIP2_DATA_PIN`, `STRIP2_NEXT_BUTTON_PIN`,
`STRIP2_PREV_BUTTON_PIN`, `STRIP2_LEDS`, `STRIP2_COLOR_ORDER`, `STRIP2_PATTERN_SET`,
`STRIP2_RING_LEDS`, `STRIP2_RING_START`.

```cpp
#define STRIP_DATA_PIN 12      // strip 1
#define NEXT_BUTTON_PIN 6
#define STRIP_COUNT 2          // strip 2: data on 11, button on 5 (the defaults)
#define STRIP_MILLIAMPS 5000   // shared by both strips
```

- **Default pins:** strip 2 is one pin below strip 1 (data `STRIP_DATA_PIN - 1`, button
  `NEXT_BUTTON_PIN - 1`); its other settings default to strip 1's, except
  `STRIP2_RING_START` (0). **Strips 3
  and 4 have no default pins**: one lower again would put buttons on pins 4 and 3,
  which are the I2C pins (fuel gauge) on the ESP32 Feathers and aren't on the M0/M4
  headers, so set `STRIP3_DATA_PIN` and `STRIP3_NEXT_BUTTON_PIN` (and 4) yourself.
- **Current:** `STRIP_MILLIAMPS` is the total. Each frame it's split between the strips in
  proportion to what each would draw, so a strip showing trains leaves more for the others.
- **Buttons** act on their own strip only. One strip calibrates at a time (whichever
  button started it); the others keep running.
- **Serial:** commands go to every strip until `s<n>` picks one: `./send.sh s2K` holds
  pattern K on strip 2, `./send.sh s2k` calibrates strip 2, `s0` goes back to all. The
  pick lasts until the next `s` or a reboot. `?` lists every strip.
- **Memory:** each strip takes about 1.8KB of RAM at `STRIP_MAX_LEDS` 300. Fine on the
  ESP32s; on the M0 four strips leave ~5KB free (lower `STRIP_MAX_LEDS` if it gets tight).
- **ESP32 output:** with more than one strip, each strip gets its own RMT channel
  instead of Adafruit NeoPixel's `show()`, whose ESP32 driver moves one shared channel
  from pin to pin and leaves the others floating (see `strip.h`).

## Buttons

Wire a pushbutton from the button pin to 3V (or to GND with `BUTTON_WIRING
BUTTON_TO_GND`). Never make a button pin an output: a press would short it.

- **Short press:** next pattern in the current set (previous, on `PREV_BUTTON_PIN`), and
  stop rotating.
- **Hold 1s, then release:** resume rotating that set. (It acts on release, so it can
  tell this apart from the 3s hold.)
- **Hold 3s:** calibrate the LED count (below). The first 10 LEDs start flashing; let go.

With several strips, each strip's buttons act on that strip only.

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
ignore it once the firmware changes. Over serial, `k` starts calibration and `p` acts as
a press, for a board without a button. With several strips, each has its own count:
pick the strip first (`./send.sh s2k`).

## Patterns

Patterns come in **pattern sets**. Each strip has one (`STRIP_PATTERN_SET`,
`STRIP2_PATTERN_SET`, ...): it rotates through that set, the letter keys pick from it
(`A` = its first pattern), and the buttons step through it. Digits `0`-`9` pick the
originals on any strip, and `a` cycles every pattern in every set.

| Set | Patterns | For |
|---|---|---|
| `PATTERNS_XMAS` (the default) | Christmas, `A`-`M` (below) | strips and strings |
| `PATTERNS_RINGS` | Ring Christmas, `A`-`H` (below) | strips made of LED rings |
| `PATTERNS_MATRIX` | Matrix Christmas, `A`-`J`, or `A`-`M` on a tall grid (below) | grids, such as the NeoPixel FeatherWing |
| `PATTERNS_ORIGINAL` | The 10 originals | |

With two strips on different sets, one letter means a different pattern on each: with
one strip on `PATTERNS_XMAS` and one on `PATTERNS_RINGS`, `./send.sh C` shows snowfall on the
first and comets on the rings.

### Christmas (`PATTERNS_XMAS`)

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
`stripes()` in each pattern function in `lib/Lights/src/patterns.h`. A new pattern goes
at the end of its set's list in the table there: it joins the set's rotation and gets the
next letter.

### Ring Christmas (`PATTERNS_RINGS`)

For a strip made of LED rings: `STRIP<n>_RING_LEDS` per ring (12), starting at LED
`STRIP<n>_RING_START`. Set the strip's LED count to cover every ring (and calibrate it
like any strip). The LEDs before the first ring, such as a sacrificial pixel, show the
rings' average color, never fully dark, so you can tell the board is running even with
the rings unplugged. Other patterns (digits, `a`) treat the strip as one line,
sacrificial pixel included.

| Key | Pattern |
|---|---|
| `A` | Wreaths: shimmering evergreen with red berries every 4th LED and gold glints |
| `B` | Peppermint swirls: red and white turning, neighboring rings in opposite directions, like gears |
| `C` | Comets: one per ring, each its own Christmas color, with fading tails, neighbors going opposite ways |
| `D` | Colors hopping: each ring a solid Christmas color, crossfading on to the next ring every 2s |
| `E` | Snowflakes: arms glowing and fading (each ring in its own time) on midnight blue, with glints between |
| `F` | Fill and empty: each ring fills one LED at a time in a Christmas color, then empties; rings take turns |
| `G` | Orbiting bulbs: red, green and gold bulbs gliding slowly around, neighboring rings opposite ways |
| `H` | Red/green wave: rings swell and dim in turn, trading red and green while dark |

### Matrix Christmas (`PATTERNS_MATRIX`)

For a grid of LEDs in rows: `MATRIX_WIDTH` x `MATRIX_HEIGHT` (8 x 4 for the NeoPixel
FeatherWing), LED 0 starting the first row. The patterns draw a picture with "up" at LED
0's row; if the snow falls sideways or the text reads backwards, set `MATRIX_ROTATION`
(clockwise turns of 90). With `MATRIX_ROTATION` 90 or 270 the FeatherWing's picture is 4
wide and 8 tall, standing up like a tree topper. A grid taller than it's wide gets its own
list, further below.

On a wide grid:

| Key | Pattern |
|---|---|
| `A` | Tree-topper star: a warm white heart with five gold rays turning slowly, glinting |
| `B` | Snowfall: flakes drifting down past midnight blue onto a white drift along the bottom |
| `C` | Candy cane: diagonal red and white stripes drifting across |
| `D` | Peppermint swirl: red and white arms curling around the center, turning |
| `E` | Glass bauble: one rich color, shaded, with a glint sweeping across; a new color each sweep |
| `F` | Tree lights: evergreen shimmer with colored bulbs glowing in their own time |
| `G` | Yule log: flames flickering up from the bottom |
| `H` | Ornaments popping: rings of Christmas colors swelling out from spots and fading |
| `I` | Red, gold and green melting into each other |
| `J` | Scrolling text: `MATRIX_TEXT` ("MERRY CHRISTMAS") in alternating red and green letters |

On a tall grid (as on huzzah32-black), the text doesn't fit, so pictures take its place.
`B`, `G`, `H` and `I` are the same as above; the rest are redrawn or new:

| Key | Pattern |
|---|---|
| `A` | Spinning star: four points, the upright ones long, turning about its vertical axis |
| `B` | Snowfall |
| `C` | Candy cane: the diagonal stripes climb |
| `D` | Two peppermint pinwheels, stacked, turning opposite ways |
| `E` | Glass bauble, with the glint sweeping from top to bottom |
| `F` | Christmas tree: a star, green branches with glowing bulbs, and a trunk |
| `G` | Yule log |
| `H` | Ornaments popping |
| `I` | Red, gold and green melting into each other |
| `J` | Pictures scrolling up, each stopping for a look: candy cane, stocking, snowman, present, bell |
| `K` | Candle: a striped stick in a gold holder, its flame swaying and flickering |
| `L` | Fireworks: a gold rocket climbs, then bursts in Christmas colors |
| `M` | Red and green ribbons winding up around an invisible pole |

The pictures are strings of color letters in `matrixPictures()` in
`lib/Lights/src/patterns_matrix.h`, so they're easy to change or add to.

## Remembering the pattern (`REMEMBER_PATTERN`)

On by default. The last choice made with a button or serial (a fixed pattern, or
rotating) is restored at power-up. It's saved only when someone chooses, never on the
automatic rotation, and only 5s after the last choice, so tapping through patterns costs
one flash write; it skips the write if nothing changed.

- M0/M4: stored in the chip's program flash (FlashStorage). **Reflashing clears it.**
  The calibrated LED count is stored the same way, separately.
- ESP32-S2/S3: stored in NVS (Preferences), which survives reflashing.
- RP2040: stored in the core's emulated EEPROM (a flash sector past the program), which
  also survives reflashing.
- With several strips, each strip's choice is remembered. On the ESP32s, adding strips
  keeps strip 1's saved choice; going back to fewer strips forgets all of them.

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
