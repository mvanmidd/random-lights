# Feather M0 Basic Proto + WS2812B LED strip

Port of `../feather-esp32s2-ws2812b/lights` (same patterns and serial commands) to an
Adafruit Feather M0 Basic Proto (SAMD21, 48MHz, 3.3V logic), plus 13 Christmas
patterns that it rotates through by default. It's a semi-permanent install in a
kid's room, flashed with `REMEMBER_PATTERN=1` so a chosen pattern survives power-downs.

| Thing | Value |
|---|---|
| Board target (FQBN) | `adafruit:samd:adafruit_feather_m0` |
| USB IDs | Adafruit `239A`; sketch PID `800B`, bootloader PID `000B`/`0015` |
| Strip data pin | **12** (silkscreen) |
| Strip power | Wired to **BAT** (runs from the LiPo, or the charger while on USB) |
| Color order | GRB (verified with the R, G, B color check) |
| Battery sense | VBAT /2 divider on A7 = **pin 9**: keep pin 9 free |
| Status LED | Red LED, pin 13 |
| Pattern button | Pin **6** to **3V** (internal pull-down, no resistor needed; never make pin 6 an output). Short press = next pattern in the current set, stops rotating; hold 1s = resume rotating |
| LED output library | **Adafruit NeoPixel**, not FastLED (see "What we learned") |

## Use

```sh
REMEMBER_PATTERN=1 ./flash.sh   # compile + upload lights/ (how the installed board is flashed)
./flash.sh            # same, without remembering the pattern (the code's default)
./send.sh x           # rotate the Christmas patterns (default at boot, 30s each)
./send.sh K           # hold one Christmas pattern (A-M)
./send.sh 3           # hold original pattern 0-9
./send.sh a           # cycle all 23 patterns, 10s each
./send.sh '?'         # current pattern, rotation mode, and whether REMEMBER_PATTERN is on
./send.sh r           # reboot (e.g. to check what's restored)
./send.sh b           # battery now  ('h' = history CSV, 'c' = clear history)
./monitor.sh 15       # watch serial (battery prints every 10s while on USB)
```

If the board isn't on USB, or a sketch crashed it: double-tap RESET (red LED pulses
= bootloader), and `flash.sh` flashes it with bossac. `WAIT_SECS=600 ./flash.sh` waits
for you to plug it in.

## Patterns

| Key | Pattern |
|---|---|
| `0`–`9` | Originals from the ESP32-S2 sketch: candle, solid white, pastel bands, rotating bar, chaser, color check, rainbow, comet, sparkle, breathe |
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
board. The stripes (`B`, `F`–`H`) and trains (`I`–`M`) were added because the son
loves `B` as "trains going up and down the tree". The trains leave most LEDs dark, so
they run at up to full brightness (`SPARSE_BRIGHTNESS`); the 400mA limit then decides
how bright they really get. The dense patterns use `BRIGHTNESS` (64). Train length,
spacing, speed (tenths of an LED per second) and colors are the arguments to
`addTrains()` and `stripes()` in each pattern function.

The Christmas patterns light the first `XMAS_LEDS` (140) LEDs and keep the rest off.
New Christmas patterns go at the end of `patterns[]`: they join the rotation and get the
next letter automatically.

## Remembering the pattern (`REMEMBER_PATTERN` feature flag)

Off in the code by default; turned on at build time with `REMEMBER_PATTERN=1 ./flash.sh`.
When on, the last choice made with the button or serial is restored at power-up:
either a fixed pattern or "rotating" (Christmas or all).

- It's stored in the chip's own program flash (FlashStorage library; the M0 has no
  EEPROM and the Basic Proto has no SPI flash chip). **Reflashing clears it**, and the
  board starts from the default Christmas rotation.
- To limit flash wear (~10,000 writes), it saves only after someone chooses, never on
  the automatic rotation, and only 5s after the last choice, so tapping through
  patterns costs one write. It skips the write if nothing changed.
- Tested 2026-12-14: a fixed pattern and the Christmas rotation each survived a
  reboot (`./send.sh r`).
Change it, or `XMAS_CYCLE_MS` for the rotation speed, at the top of `lights/lights.ino`.

## Battery (differs from the ESP32-S2 version)

- There's no fuel gauge: charge % is estimated from voltage with a typical LiPo
  curve. It reads low while LEDs draw current and near 100% while charging. There's
  no charge-rate column.
- USB connected = the host's 1ms USB frames are arriving. A sleeping host looks
  "unplugged".
- Red LED every 3s: 3 blinks > 60%, 2 > 25%, 1 below. On USB it's inverted (mostly
  on, short off-blinks).
- Serial output is skipped while off USB (writes would stall). Run `./send.sh h`
  **before reflashing** after a battery test: flashing reboots the board and clears the log.
- Low-battery cutoff: three readings in a row below 3.5V turn the strip off; it turns
  back on above 3.6V or on USB.

## What we learned bringing it up (2026-12-10)

- **FastLED 3.10.9's output doesn't work on this board.** It compiles and runs, but the
  strip stayed dark. Adafruit NeoPixel on the same pin and wiring lit it right away.
  `lights/` therefore uses FastLED only for colors and pattern math (CRGB, noise,
  blending); `showStrip()` applies the brightness (64) and 400mA power limit (USB wall power) with
  FastLED's power model and sends pixels with NeoPixel. Don't go back to
  `FastLED.show()` here without testing on hardware.
- **Symptoms of that failure, for next time:** strip fully dark; V+ at the strip
  swung between 3.4V and 4.1V while the sketch ran, yet was a steady ~4.1V when
  nothing drove the strip. Pin 12 had a working signal and continuity to the first
  LED's DIN, so wiring was fine.
- **Measure data only at the first LED's DIN pad.** Each LED regenerates the signal
  for the next, so there's no continuity past the first LED, and a slow on/off test
  signal doesn't show up there either (LEDs only pass along valid LED data).
- **A steady BAT reading means a battery is connected.** With a battery attached the
  BAT pin held 4.15–4.19V (charging). With no battery it would swing by hundreds of
  mV as the charger hunts; `diag/` measures that spread.
- **Debugging sketches:** `diag/` toggles pin 12 and the red LED every 2s and prints
  VBAT min/avg/max; `neotest/` cycles the strip R, G, B using only NeoPixel. Flash
  `lights/` again afterwards.
- **Core quirks:** Arduino's `min`/`max` clash with FastLED's on this core (use
  `fminf`/`fmaxf` or a ternary), and `printf` can't format floats (use
  `Serial.print(x, digits)`).
- 3.3V data is fine with the strip on BAT (~3.7–4.2V). On a 5V supply it'd be
  marginal: if animations glitch, add a ~330Ω series resistor or a level shifter.
