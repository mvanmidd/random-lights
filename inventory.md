# Board inventory

One row per board. **Serial** is the board's USB serial number (`./inventory.sh` prints it
for every connected board); it's fixed in the chip and survives reflashing. **Name**
should match a physical label on the board. `./inventory.sh` reads this table, so keep it
a single table with these columns (add columns at the end if needed).

| Name | Board | Serial | Power | LEDs | Firmware | Notes |
|---|---|---|---|---|---|---|
| m4-teddy-tree | Feather M4 Express | D2667801535034524D202020FF0F4027 | 5A wall adapter | 130 | devices/m4-teddy-tree | Christmas lights in a kid's room, 5A limit, pattern button on pin 6 |
| (unnamed) | Feather ESP32-S3 No PSRAM | 80:53:e0:6b:7d:30 | Dedicated 5V supply; battery attached | 140 | devices/esp32s3-christmas | Christmas lights, 4A limit. Still on the build without pattern saving |
| m0 | Feather M0 Basic Proto | 92BC5DDB50324130472E3120FF182226 | Battery box (2000mAh LiPo) | 100 | devices/m0 | Christmas lights, 1A limit, pattern button on pin 6 |
| (unnamed) | Feather ESP32-S2 | ? | ? | 60 | feather-esp32s2-ws2812b | Original patterns, fuel gauge |

To fill in a `?` serial: plug the board in (running its sketch, not in the bootloader)
and run `./inventory.sh`.
