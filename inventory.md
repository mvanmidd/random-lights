# Board inventory

One row per board. **Serial** is the board's USB serial number (`./inventory.sh` prints it
for every connected board); it's fixed in the chip and survives reflashing. **Name**
should match a physical label on the board. `./inventory.sh` reads this table, so keep it
a single table with these columns (add columns at the end if needed).

| Name | Board | Serial | Power | LEDs | Firmware | Notes |
|---|---|---|---|---|---|---|
| m4-teddy-tree | Feather M4 Express | D2667801535034524D202020FF0F4027 | 5A wall adapter | 130 | devices/m4-teddy-tree | Christmas lights in a kid's room, 5A limit, pattern button on pin 6 |
| (unnamed) | Feather ESP32-S3 No PSRAM | 80:53:e0:6b:7d:30 | Dedicated 5V supply; battery attached | 140 | devices/esp32s3-christmas | Christmas lights, 4A limit. Still on the build without pattern saving |
| m0 | Feather M0 Basic Proto | 92BC5DDB50324130472E3120FF182226 | Battery box (2000mAh LiPo) | 49 | devices/m0 | Sacrificial pixel + four 12-LED rings (GRB), ring patterns, 1A limit, pattern button on pin 6. Drove a 100-LED string until 2026-12-22 |
| (unnamed) | Feather ESP32-S2 | ? | ? | 60 | feather-esp32s2-ws2812b | Original patterns, LC709203F fuel gauge (0x0B) |
| s2-black-white | Feather ESP32-S2 | cc:8d:a2:91:bb:88 | 5A wall adapter | 100 + ? | devices/s2-black-white | Named for its black/white headers. MAX17048 fuel gauge (0x36). STEMMA QT connector removed (a pad tore off); gauge checked OK afterwards on 2026-12-20. Two outputs: strip 1 (pin 12, button 6) is a BGR pebble strand behind a sacrificial pixel; strip 2 (pin 11, button 5) is a standard GRB strip (four 12-LED rings until 2026-12-22; LED count not measured yet). Both run the Christmas patterns. 5A shared |
| rp2040-green | Feather RP2040 | DF625857C760362B | - | - | devices/rp2040-green | **Unused** since 2026-12-22 (its NeoPixel FeatherWing moved to huzzah32-black). Still has the matrix firmware: wing data on D6 = GPIO8, 500mA. No battery sense |
| huzzah32-black | HUZZAH32 ESP32 Feather | 022AF1A2 | USB (500mA limit) | 32 | devices/huzzah32-black | Under a NeoPixel FeatherWing (4 x 8, data on pad 12), running the tall matrix patterns. Tree topper, standing on end since 2026-12-23 (the old left edge is the bottom). No buttons. Serial number is its CP2104 USB chip's |

To fill in a `?` serial: plug the board in (running its sketch, not in the bootloader)
and run `./inventory.sh`.
