# Hardware notes

## All boards

- **Strip output goes through Adafruit NeoPixel, not FastLED.** FastLED is used only
  for colors and pattern math. FastLED 3.10.9's output left the M0's strip dark (see
  below); NeoPixel works on all of these boards. Don't switch to `FastLED.show()` without
  testing on hardware.
- **3.3V data into a 5V-powered strip is marginal.** Fine with the strip on BAT
  (~3.7–4.2V, as on the M0). On a 5V supply (M4, ESP32-S3, s2-black-white), if
  animations glitch, add a ~330Ω series resistor on the data line or a level shifter
  (e.g. 74AHCT125), or a sacrificial pixel near the board (as on s2-black-white).
- **Several strips on an ESP32 need their own RMT channels.** Adafruit NeoPixel 1.15's
  ESP32 driver keeps one RMT channel and moves it to whichever pin is showing; the pin
  it leaves is released (floating) until that strip's next show, an invitation to
  flicker. So with `STRIP_COUNT` > 1 on an ESP32, `strip.h` sends each strip on its own
  channel via the core's `rmtInit`/`rmtWrite` (same timing as the library). First run on
  the ESP32-S2 on 2026-12-21, with strip 1 on the s2-black-white strand and strip 2
  unconnected. Single-strip boards keep the library's `show()`.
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

## HUZZAH32 ESP32 Feather (`huzzah32-black`)

| Thing | Value |
|---|---|
| Board target (FQBN) | `esp32:esp32:featheresp32` (the original ESP32) |
| USB | Through a Silicon Labs CP2104 serial chip: VID `10C4`, PID `EA60` (newer boards: WCH CH9102, `1A86`/`55D4`). Port `/dev/cu.usbserial-<serial>`. The serial number is the CP2104's |
| LEDs | NeoPixel FeatherWing, 4 x 8, 500mA. Data on pad **12** = GPIO12 (set with the wing's solder bridges). Mounted on end, column 0 at the bottom: `MATRIX_ROTATION` 270 |
| Battery | VBAT /2 divider on A13 (GPIO35, internal), read with `analogReadMilliVolts` (the ESP32's ADC isn't linear) |
| Bootloader | None to enter by hand: the serial chip's DTR/RTS lines reset it into the ROM bootloader for each upload |

- **GPIO12 is a strapping pin on the original ESP32** (it picks the flash voltage at reset):
  if something holds it high at power-up, the board doesn't boot. (Not on the ESP32-S2/S3,
  SAMD or RP2040 boards, whose pin 12 is an ordinary pin.) The wing's data input doesn't, so it's fine
  as the wing's data pin; avoid it for anything with a pull-up.
- **No way to tell USB from battery.** The serial chip hides whether a host is there, so
  the firmware always counts it as on USB (UART writes never stall, so printing is
  harmless). The low-battery cutoff can't work, and turning it on is a compile error.
- Same NVS settings code as the S2/S3 (`platform_esp32.h`): saved settings survive
  reflashing.

## Feather RP2040 (`rp2040-green`)

Unused since 2026-12-22: its FeatherWing moved to huzzah32-black.


| Thing | Value |
|---|---|
| Board target (FQBN) | `rp2040:rp2040:adafruit_feather` (Earle Philhower's arduino-pico core) |
| USB IDs | Sketch: Adafruit `239A`, PID `80F1` (also `81F1`/`C0F1`/`C1F1`). BOOTSEL bootloader: no serial port, a USB drive named `RPI-RP2` |
| LEDs | NeoPixel FeatherWing, 4 x 8 (32 LEDs), data on the D6 pad = **GPIO8** (the wing's default jumper), GRB, rows of 8 all running the same way |
| Power | From the Feather (USB, or a battery). 32 LEDs at full white would be ~2A, so the limit is 500mA |
| Battery | No VBAT sense pin on this Feather: `BATTERY_NONE`, no cutoff |
| Bootloader | Hold BOOTSEL, tap RESET, release BOOTSEL; `flash.sh` copies the UF2 to the drive |

- Saved settings use the core's EEPROM emulation (one 4KB flash sector), which survives
  reflashing like the ESP32s' NVS; `firmwareId()` hashes the program image so the LED
  count calibration is still forgotten on new firmware.
- **Pin numbers are GPIO numbers, not silkscreen labels.** In arduino-pico, `6` means GPIO6,
  which is the pad labelled **D4**. The pads labelled D4, D5 and D6 are GPIO 6, 7 and 8;
  D9 to D13 and D24/D25 match their GPIOs. With `STRIP_DATA_PIN 6` the wing stayed dark
  (2026-12-22). Other boards in this repo use the silkscreen numbers.
- The onboard NeoPixel (pin 16) isn't used; it may keep whatever color it last had.

## Feather ESP32-S2 (`s2-black-white`)

| Thing | Value |
|---|---|
| Board target (FQBN) | `esp32:esp32:adafruit_feather_esp32s2` |
| USB IDs | Sketch: Adafruit `239A`, PID `80EB`/`80EC` (UF2 bootloader `00EB`). ROM bootloader: Espressif `303A` |
| Strips | Two outputs on a shared 5A wall adapter. Strip 1: data on pin 12, button 6, Adafruit 6026 pebble strand with **BGR** color order (`STRIP_COLOR_ORDER NEO_BGR`), behind a GRB sacrificial pixel on the board. Strip 2: data on pin 11, button 5, a standard GRB strip on the Christmas patterns (until 2026-12-22 it was a sacrificial pixel and four 12-LED rings on `PATTERNS_RINGS`) |
| Battery | Fuel gauge, same code as the ESP32-S3. This board has a MAX17048 at 0x36 (the original S2 in `feather-esp32s2-ws2812b/` has an LC709203F at 0x0B). Low-battery cutoff off: no battery in use |
| Bootloader | Hold BOOT, tap RESET, release BOOT; `flash.sh` flashes the merged image with esptool |

- Same platform code as the ESP32-S3 (`platform_esp32.h`): NVS settings survive
  reflashing, and USB state comes from the USB core's events.
- **The MAX17048 answers without a battery.** It runs off VBAT, which the charger holds
  at ~4.2V when no battery is attached, so readings appear but the % and rate mean nothing.
- **Fuel gauge check (2026-12-20):** the STEMMA QT connector was removed and one of its pads
  tore off. Afterwards the gauge still read correctly: VERSION `0x0012`, CONFIG `0x971C`
  (default), a write/readback OK, and 200 VCELL reads with no failures at a steady 4.226V
  (charger output, no battery). A chip with a broken ground connection would read low or
  erratically, or not answer at all.
- **Color order (2026-12-21):** this strand isn't GRB, and the product page doesn't say
  what it is. `tools/colororder` sends pure R, G, B in GRB order. The sacrificial pixel
  showed the true color, and the strand showed G→blue, R→green, B→red, so its bytes are
  B, G, R. (It first looked like a red/blue swap; the controlled test showed all three
  had moved.) With BGR set, the sacrificial pixel shows wrong colors, which is harmless.
