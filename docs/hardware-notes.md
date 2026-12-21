# Hardware notes

## All boards

- **Strip output goes through Adafruit NeoPixel, not FastLED.** FastLED is used only
  for colors and pattern math. FastLED 3.10.9's output left the M0's strip dark (see
  below); NeoPixel works on all three boards. Don't switch to `FastLED.show()` without
  testing on hardware.
- **3.3V data into a 5V-powered strip is marginal.** Fine with the strip on BAT
  (~3.7–4.2V, as on the M0). On a 5V supply (M4, ESP32-S3), if animations glitch, add a
  ~330Ω series resistor on the data line or a level shifter (e.g. 74AHCT125).
- **Firmware backups: not needed.** The firmware these boards shipped with doesn't
  matter, so there's no need to back up before flashing. (`backups/`, untracked, only
  has the ESP32-S2's original.)

## Feather M0 Basic Proto (`m0`)

| Thing | Value |
|---|---|
| Board target (FQBN) | `adafruit:samd:adafruit_feather_m0` |
| USB IDs | Adafruit `239A`; sketch PID `800B`, bootloader PID `000B`/`0015` |
| Strip | Data on pin 12; power from **BAT** (the LiPo, or the charger while on USB). GRB |
| Battery sense | VBAT /2 divider on A7 = **pin 9**: keep pin 9 free |
| Bootloader | Double-tap RESET (red LED pulses); sketch at 0x2000 |

What we learned bringing it up (2026-12-10):

- **FastLED 3.10.9's output doesn't work on this board.** It compiles and runs, but the
  strip stayed dark. Adafruit NeoPixel on the same pin and wiring lit it right away.
- **Symptoms of that failure, for next time:** strip fully dark; V+ at the strip swung
  between 3.4V and 4.1V while the sketch ran, yet was a steady ~4.1V when nothing drove
  the strip. Pin 12 had a working signal and continuity to the first LED's DIN.
- **Measure data only at the first LED's DIN pad.** Each LED regenerates the signal for
  the next, so there's no continuity past the first LED, and a slow on/off test signal
  doesn't show up there either (LEDs only pass along valid LED data).
- **A steady BAT reading means a battery is connected.** With a battery attached the
  BAT pin held 4.15–4.19V (charging). With no battery it swings by hundreds of mV as the
  charger hunts; `tools/diag/` measures that spread.
- **Debugging sketches:** `./flash.sh tools/diag` toggles pin 12 and the red LED every 2s
  and prints VBAT min/avg/max; `./flash.sh tools/neotest` cycles the strip R, G, B using
  only NeoPixel. Flash the device again afterwards.
- **Core quirks:** Arduino's `min`/`max` clash with FastLED's on the SAMD core (use
  `fminf`/`fmaxf` or a ternary), and `printf` can't format floats (use
  `Serial.print(x, digits)`). The SAMD core compiles as C++11.

## Feather M4 Express (`m4-teddy-tree`)

| Thing | Value |
|---|---|
| Board target (FQBN) | `adafruit:samd:adafruit_feather_m4` |
| USB IDs | Adafruit `239A`; sketch PID `8022`/`8026`, bootloader PID `0022` |
| Strip | Data on pin 12; dedicated 5V supply (5A) |
| Battery sense | VBAT divider on A6 (internal), so pin 9 is free. Low-battery cutoff off: the strip isn't on the battery, and with none attached VBAT reads the charger's noisy output |
| Bootloader | Double-tap RESET (onboard NeoPixel turns green); sketch at 0x4000 |

- FlashStorage reserves an 8KB flash page per saved setting (the SAMD51's erase size).
- At brightness 64 the busiest pattern draws about 1.4A, so the 5A limit rarely dims
  anything; raise `STRIP_BRIGHTNESS` to use more of the supply.

## Feather ESP32-S3 No PSRAM (`esp32s3-christmas`)

| Thing | Value |
|---|---|
| Board target (FQBN) | `esp32:esp32:adafruit_feather_esp32s3_nopsram` |
| USB IDs | Sketch: Adafruit `239A`, PID `8113`/`8114`. ROM bootloader: Espressif `303A` |
| Strip | Data on pin 12 (GPIO12); dedicated 5V supply (4A) |
| Battery | Fuel gauge (LC709203F or MAX17048), read as on the ESP32-S2: the LC709203F with raw I2C, since Adafruit's library breaks the bus on this core. Not found without a battery, and then the low-battery cutoff stays off |
| Bootloader | Hold BOOT, tap RESET, release BOOT; `flash.sh` flashes the merged image with esptool |

- Saved settings live in NVS, which survives reflashing (unlike the SAMD boards).
- USB state comes from the USB core's events; `beginUsb()` runs before `Serial.begin()`
  to catch them.
