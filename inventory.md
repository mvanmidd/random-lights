# Board inventory

One row per board. **Serial** is the board's USB serial number (`./inventory.sh` prints it
for every connected board); it's fixed in the chip and survives reflashing. **Name**
should match a physical label on the board. `./inventory.sh` reads this table, so keep it
a single table with these columns (add columns at the end if needed).

| Name | Board | Serial | Power | LEDs | Firmware | Notes |
|---|---|---|---|---|---|---|
| m4-teddy-tree | Feather M4 Express | D2667801535034524D202020FF0F4027 | 5A wall adapter | 130 | feather-m4-ws2812b | Christmas lights, 5A limit, pattern button on pin 6 |
| (unnamed) | Feather ESP32-S3 No PSRAM | 80:53:e0:6b:7d:30 | Dedicated 5V supply; battery attached | 140 | feather-esp32s3-ws2812b | Christmas lights, 4A limit. Still on the build without pattern saving |
| (unnamed) | Feather M0 Basic Proto | ? | USB wall power | 140 | feather-m0-ws2812b | Christmas lights in a kid's room, 400mA limit, pattern button on pin 6 |
| (unnamed) | Feather ESP32-S2 | ? | ? | 60 | feather-esp32s2-ws2812b | Original patterns, fuel gauge |

To fill in a `?` serial: plug the board in (running its sketch, not in the bootloader)
and run `./inventory.sh`.
