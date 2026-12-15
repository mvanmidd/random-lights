# Feather ESP32-S3 (No PSRAM) + WS2812B LED strip

Christmas lights from `../feather-m0-ws2812b/lights` (all 23 patterns, the 13-pattern
Christmas rotation, the pin 6 button, the serial commands and the `REMEMBER_PATTERN`
flag), with the fuel-gauge battery code from `../feather-esp32s2-ws2812b/lights`.
Runs from a dedicated 5V supply, so the strip's current limit is **4A**.

| Thing | Value |
|---|---|
| Board target (FQBN) | `esp32:esp32:adafruit_feather_esp32s3_nopsram` |
| USB IDs | Sketch: Adafruit `239A`, PID `8113`/`8114`. ROM bootloader: Espressif `303A` |
| Strip data pin | **12** (silkscreen; GPIO12) |
| Pattern button | Pin **6** to **3V** (internal pull-down; never make pin 6 an output) |
| Status LED | Red LED, pin 13: battery level blinks, like the M0 |
| Strip power | Dedicated 5V supply; current limit `MAX_MILLIAMPS` = 4000 |
| Battery | Fuel gauge (LC709203F or MAX17048, read as on the ESP32-S2). With no battery attached it isn't found and the low-battery cutoff stays off |
| LED output library | Adafruit NeoPixel (FastLED for colors/math only), same as the M0 |

## Use

Same commands as the M0 (see its README for the pattern list):

```sh
./flash.sh                      # compile + upload lights/ (REMEMBER_PATTERN off)
REMEMBER_PATTERN=1 ./flash.sh   # same, keeping the chosen pattern across power-downs
./send.sh x                     # rotate Christmas patterns ('A'-'M' to hold one)
./send.sh '?'                   # current pattern and settings
./monitor.sh 15
```

If an upload fails or the sketch crashes USB: hold BOOT, tap RESET, release BOOT, and
run `./flash.sh` (it flashes the ROM bootloader directly with esptool).

## Differences from the M0 version

- `REMEMBER_PATTERN` saves to NVS (ESP32 Preferences), which **survives reflashing**
  (the M0's flash storage is wiped by each upload).
- USB state comes from the USB core's mount and suspend events, as on the ESP32-S2.
- `battery.h` is the ESP32-S2's, plus `beginBattery()`/`updateUsb()` for this sketch.
- The pattern code is a copy of the M0's, so pattern changes need making in both
  folders for now.

## Firmware backups: not needed

The firmware this board shipped with doesn't matter, so it wasn't backed up and there's
no need to back up before flashing. (`../backups/` only has the ESP32-S2's original.)

## Caution

With the strip on 5V, the board's 3.3V data signal is slightly below what WS2812Bs
expect at that supply. If animations glitch, add a ~330Ω series resistor on the data
line or a level shifter (e.g. 74AHCT125).
