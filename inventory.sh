#!/bin/bash
# List every connected Feather and look it up in inventory.md by USB serial number.
# Usage: ./inventory.sh
#
# Boards are matched by Adafruit's USB vendor ID (0x239A), plus Espressif's (0x303A)
# for an ESP32 sitting in its ROM bootloader, and the USB serial chips on the HUZZAH32
# (Silicon Labs CP2104, WCH CH9102; other gadgets use these too). A board in a bootloader may report a
# different serial than its sketch does, so for lookups, have it running its sketch.
set -euo pipefail
cd "$(dirname "$0")"

arduino-cli board list --format json | python3 -c '
import json, sys

# Parse the inventory table: rows after the header whose first cell is "Name".
rows, header = {}, None
for line in open("inventory.md"):
    if not line.startswith("|"):
        continue
    cells = [c.strip() for c in line.strip().strip("|").split("|")]
    if header is None:
        if cells and cells[0] == "Name":
            header = cells
        continue
    if set("".join(cells)) <= set("-: "):
        continue  # the |---|---| separator
    row = dict(zip(header, cells))
    if row.get("Serial", "?") not in ("", "?"):
        rows[row["Serial"].lower()] = row

BOOTLOADER_PIDS = {"0x000b", "0x0015", "0x0022", "0x0113", "0x00eb"}  # M0, M4, ESP32-S3/S2 UF2
found = 0
for p in json.load(sys.stdin).get("detected_ports", []):
    props = p["port"].get("properties", {})
    vid, pid = props.get("vid", "").lower(), props.get("pid", "").lower()
    if vid not in ("0x239a", "0x303a", "0x10c4", "0x1a86"):
        continue
    found += 1
    port = p["port"]["address"]
    serial = props.get("serialNumber", "")
    kind = ", ".join(b.get("name", "") for b in p.get("matching_boards", [])) or \
        ("USB serial chip: a HUZZAH32?" if vid in ("0x10c4", "0x1a86") else "unknown board")
    note = "  (in a bootloader: serial may not match; reset it to run its sketch)" \
        if vid == "0x303a" or pid in BOOTLOADER_PIDS else ""
    row = rows.get(serial.lower())
    if row:
        name = row["Name"]
        print(f"{name}  on {port}{note}")
        for key in header[1:]:
            label, value = key + ":", row.get(key, "")
            print(f"    {label:10} {value}")
    else:
        shown = serial or "(none reported)"
        print(f"NOT IN INVENTORY  on {port}{note}")
        print(f"    Board:     {kind}")
        print(f"    Serial:    {shown}")
        print("    Add a row to inventory.md with this serial.")
    print()
if not found:
    print("No Feathers connected.")
'
