#!/bin/bash
# Compile and upload a sketch to the Adafruit Feather ESP32-S2.
# Usage: ./flash.sh [sketch_dir]   (default: lights)
#
# Normal case: a sketch is running, and arduino-cli resets the board into its ROM
# bootloader itself. If the board is already sitting in the ROM bootloader (e.g.
# after a failed upload, or holding BOOT while pressing RESET), this flashes it
# directly with esptool. If no board is found, it waits for one.
set -euo pipefail
cd "$(dirname "$0")"

SKETCH="${1:-lights}"
FQBN="esp32:esp32:adafruit_feather_esp32s2"
BUILD="build/$SKETCH"
ESPTOOL="$(ls -d "$HOME"/Library/Arduino15/packages/esp32/tools/esptool_py/*/ | tail -1)esptool"
WAIT_SECS="${WAIT_SECS:-60}"

# Prints "<port> <mode>" for the Feather, mode = sketch | rom. Adafruit VID 0x239A, Espressif ROM VID 0x303A.
find_board() {
  arduino-cli board list --format json | python3 -c '
import json, sys
for p in json.load(sys.stdin).get("detected_ports", []):
    vid = p["port"].get("properties", {}).get("vid", "").lower()
    if vid in ("0x239a", "0x303a"):
        print(p["port"]["address"], "rom" if vid == "0x303a" else "sketch"); break'
}

arduino-cli compile -b "$FQBN" --output-dir "$BUILD" "$SKETCH"

BOARD="$(find_board)"
if [ -z "$BOARD" ]; then
  echo ">>> No Feather found. Waiting ${WAIT_SECS}s: plug it in, or hold BOOT and tap RESET."
  for ((i = 0; i < WAIT_SECS; i++)); do BOARD="$(find_board)"; [ -n "$BOARD" ] && break; sleep 1; done
  [ -n "$BOARD" ] || { echo "No board appeared." >&2; exit 1; }
fi
read -r PORT MODE <<< "$BOARD"

if [ "$MODE" = "rom" ]; then
  echo "Board in ROM bootloader on $PORT, flashing with esptool..."
  "$ESPTOOL" --chip esp32s2 -p "$PORT" --before no-reset --after hard-reset \
    write-flash -z 0x0 "$BUILD/$(basename "$SKETCH").ino.merged.bin"
  echo "If the sketch doesn't start, press RESET."
else
  echo "Board on $PORT, uploading via arduino-cli..."
  arduino-cli upload -b "$FQBN" -p "$PORT" --input-dir "$BUILD" "$SKETCH"
fi
