# random-lights

WS2812B LED strip controllers on Adafruit Feather boards, built and flashed
from the command line with `arduino-cli` (no Arduino IDE). Each folder is one board,
with its own `flash.sh` (compile + upload), `monitor.sh` (read serial) and `send.sh`
(send a serial command, e.g. pick a pattern); see the README in each. The Christmas
boards (M0, M4, ESP32-S3) remember the last chosen pattern across power-downs.

| Folder | Board | What it runs |
|---|---|---|
| `feather-esp32s3-ws2812b/` | Adafruit Feather ESP32-S3 (No PSRAM) | Christmas lights, 140 LEDs, 4A on a dedicated 5V supply |
| `feather-m4-ws2812b/` | Adafruit Feather M4 Express | Christmas lights, 130 LEDs, 5A on a dedicated 5V supply; pattern button |
| `feather-m0-ws2812b/` | Adafruit Feather M0 Basic Proto | Christmas lights, 140 LEDs, 400mA; pattern button |
| `feather-esp32s2-ws2812b/` | Adafruit Feather ESP32-S2 | The original pattern set, with fuel-gauge battery monitoring and logs |

One-time setup: `brew install arduino-cli`, then install the cores
(`adafruit:samd`, `esp32:esp32`) and libraries (FastLED, Adafruit NeoPixel,
Adafruit MAX1704X, FlashStorage) with `arduino-cli core install` / `lib install`.

## Inventory

`inventory.md` lists every board by its USB serial number (fixed in the chip): name
(matching a label on the board), power source, LED count and which firmware folder it
runs. `./inventory.sh` lists the connected Feathers and looks each one up, or prints the
serial to add for a board that isn't listed yet.
