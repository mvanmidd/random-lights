# Feather M4 Express + WS2812B LED strip

Christmas lights from `../feather-m0-ws2812b/lights` (all 23 patterns, the 13-pattern
Christmas rotation, the pin 6 button, the serial commands and the `REMEMBER_PATTERN`
flag) on an Adafruit Feather M4 Express (SAMD51, 120MHz). 130-LED string on a dedicated
5V supply, so the current limit is **5A**.

| Thing | Value |
|---|---|
| Board target (FQBN) | `adafruit:samd:adafruit_feather_m4` |
| USB IDs | Adafruit `239A`; sketch PID `8022`, bootloader PID `0022` |
| Strip data pin | **12** (silkscreen) |
| Pattern button | Pin **6** to **3V** (internal pull-down; never make pin 6 an output). Short press = next pattern, hold 1s = resume rotating |
| Status LED | Red LED, pin 13: battery level blinks, like the M0 |
| Strip power | Dedicated 5V supply; `MAX_MILLIAMPS` = 5000, `NUM_LEDS` = `XMAS_LEDS` = 130 |
| Battery sense | VBAT divider on A6 (internal). The low-battery strip cutoff is **off** (`STRIP_BATTERY_CUTOFF`): the strip isn't on the battery, and without one VBAT reads the charger's noisy output |

## Use

Same commands as the M0 (see its README for the pattern list and the button):

```sh
./flash.sh                      # compile + upload lights/ (remembers the chosen pattern)
REMEMBER_PATTERN=0 ./flash.sh   # same, without remembering the pattern
./send.sh x                     # rotate Christmas patterns ('A'-'M' to hold one)
./send.sh '?'                   # current pattern and settings
./monitor.sh 15
```

If the board isn't on USB, or a sketch crashed it: double-tap RESET (the onboard
NeoPixel turns green = bootloader), and `flash.sh` flashes it with bossac.
`WAIT_SECS=600 ./flash.sh` waits for you to plug it in.

## Differences from the M0 version

- VBAT is on A6 instead of A7/pin 9, so pin 9 is free.
- The bootloader takes the sketch at 0x4000 (`flash.sh` handles it).
- With `REMEMBER_PATTERN`, FlashStorage reserves an 8KB flash page (the SAMD51's erase
  size). As on the M0, reflashing clears the saved choice.
- The pattern code is a copy of the M0's (as is the ESP32-S3's), so pattern changes
  need making in each folder for now.
- At `BRIGHTNESS` 64 the busiest pattern draws about 1.4A, so the 5A limit rarely
  dims anything; raise `BRIGHTNESS` to use more of the supply.
- 3.3V data into a 5V strip is marginal: if animations glitch, add a ~330Ω series
  resistor on the data line or a level shifter (e.g. 74AHCT125).
