# Pro Micro + WS2812B LED strip

Command-line workflow for writing LED patterns on a generic Pro Micro (ATmega32u4)
driving a ~30-LED WS2812B strip. No Arduino IDE needed.

## Hardware

| Thing | Value |
|---|---|
| Board | Generic "Pro Micro" clone, ATmega32u4, 5V/16MHz |
| Shows up on USB as | "Arduino Leonardo" (VID:PID `2341:8036`), port `/dev/cu.usbmodem*`. A second clone first showed up as "Arduino Micro" (`2341:8037`); same chip, same setup. |
| Board target (FQBN) | `arduino:avr:leonardo` |
| Strip | WS2812B, GRB color order, ~30 LEDs |
| Strip data pin | Pin labeled **5** on the board (Arduino pin 5, used as `DATA_PIN 5`) |
| Power | USB: brightness is capped in code at 400mA total |

## One-time setup (already done on this Mac)

```sh
brew install arduino-cli
arduino-cli core update-index
arduino-cli core install arduino:avr
arduino-cli lib install FastLED
```

## Files

| File | What it is |
|---|---|
| `lights/lights.ino` | Main sketch: the LED patterns |
| `warmwhite/warmwhite.ino` | 15 LEDs static warm white, 50% brightness, refreshed every 5s |
| `candle/candle.ino` | 15 LEDs warm white with a gentle candle flicker, 50% brightness, 450mA cap |
| `whitepulse/whitepulse.ino` | 15 LEDs pulsing between bluish-white and 75% white every 6s, no power limit |
| `white/white.ino` | 15 LEDs solid 75% white, no power limit (~700mA) |
| `blink/blink.ino` | Bring-up sketch: blinks the RX LED and prints `heartbeat N` over serial. No strip involved. |
| `flash.sh` | Compile and upload a sketch |
| `monitor.sh` | Print serial output from the board for a few seconds |
| `send.sh` | Send a command to the running sketch over serial |

All scripts work from any directory.

## Day-to-day loop

```sh
./flash.sh              # compile + upload lights/ (default)
./flash.sh blink        # compile + upload another sketch folder
./send.sh 2             # switch to pattern 2
./send.sh a             # back to auto-cycling (every 10s)
./monitor.sh 5          # watch serial output for 5 seconds
```

If the board is on USB, `flash.sh` uploads with no button presses or replugging.
It resets the board into its bootloader with the standard 1200-baud trick.

To compile only (for checking errors without touching the board):

```sh
arduino-cli compile -b arduino:avr:leonardo lights
```

## Adding a pattern

In `lights/lights.ino`:

1. Write a function that fills `leds[]` for the current moment in time. It's called
   about 60 times a second, so it shouldn't block or call `delay()`. Use `millis()`,
   `beatsin8()`, `fadeToBlackBy()` and similar FastLED helpers for motion.
2. Declare it near the top with the other patterns' declarations.
3. Add `{"name", function}` to the `patterns[]` table. Its position in the table is
   the number you pass to `send.sh`.

```cpp
void myPattern() {
  fill_solid(leds, NUM_LEDS, CHSV(millis() / 20, 255, 255));  // slow hue cycle
}
```

Patterns 0–9 can be selected with one digit over serial. `patternStart` holds the
`millis()` time the current pattern began, if a pattern needs its own clock.

Useful FastLED reference: https://fastled.io/docs/

## Limits to keep in mind

- **RAM is 2.5KB.** Each LED takes 3 bytes. Avoid big arrays and `String`.
- **Flash is 28KB.** The current sketch uses about a third.
- **Power:** at full white, 30 LEDs can draw ~1.8A, more than USB supplies.
  `MAX_MILLIAMPS` makes FastLED dim the output to stay under that limit. If you
  give the strip its own 5V supply (with ground shared with the board), you can
  raise it.
- **Color order:** if red and green look swapped, change `GRB` in `addLeds<...>`.

## Troubleshooting: board not showing up

Check with `ls /dev/cu.usbmodem*` or `arduino-cli board list`.

- **Nothing at all on USB:** most often a charge-only cable or a loose
  micro-USB jack. Swap cables and push the plug in firmly. The power LED isn't a
  reliable sign, since it can light without a working data connection.
- **The board shows up briefly, then disappears:** the sketch on it is crashing or
  turning off USB. This was the state of the board's original firmware. To recover:
  ```sh
  WAIT_SECS=600 ./flash.sh
  ```
  Then unplug and replug the board. The script catches it during the few seconds
  it's on USB, reboots it into the bootloader, and uploads. If you put `blink` on
  first, you can confirm the board is healthy before going back to `lights`.
- **Shorting RST to GND** should also start the bootloader for about 8 seconds, and
  `flash.sh` handles that too. It didn't seem to register on this board, so
  replugging is the reliable option.
- **Note:** plugging the board in does not start the bootloader. The Caterina
  bootloader only runs after a reset, which is why `flash.sh` has to trigger one.

## Why `monitor.sh` instead of `arduino-cli monitor`

`arduino-cli monitor` exits immediately when it isn't run from an interactive
terminal (e.g. from scripts or a coding agent). `monitor.sh` and `send.sh` read and
write the serial port directly. In a normal terminal, `arduino-cli monitor -p
/dev/cu.usbmodem1101 -c baudrate=115200` works fine for interactive use.
