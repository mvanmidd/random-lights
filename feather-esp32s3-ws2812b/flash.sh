#!/bin/bash
# Compile and upload a sketch to the Adafruit Feather ESP32-S3 (No PSRAM).
# Usage: ./flash.sh [sketch_dir]          (default: lights)
#        REMEMBER_PATTERN=0 ./flash.sh   (lights/: don't save the last pattern choice across
#                                         power-downs; see lights.ino)
#
# Normal case: a sketch is running, and arduino-cli resets the board into its ROM
# bootloader itself (1200-baud touch). If the board is already sitting in the ROM
# bootloader (after a failed upload, or holding BOOT while tapping RESET), this
# flashes it directly with esptool. If no board is found, it waits for one.
set -euo pipefail
cd "$(dirname "$0")"

SKETCH="${1:-lights}"
FQBN="esp32:esp32:adafruit_feather_esp32s3_nopsram"
BUILD="build/$SKETCH"
ESPTOOL="$(ls -d "$HOME"/Library/Arduino15/packages/esp32/tools/esptool_py/*/ | tail -1)esptool"
WAIT_SECS="${WAIT_SECS:-60}"

# Prints "<port> <mode>" for the board, mode = sketch | rom. Sketch mode matches this
# board's Adafruit PIDs only, so the Feather M0 or ESP32-S2 is never picked. ROM
# bootloader mode shows up as Espressif's generic VID 0x303A (any ESP32-S2/S3 in
# that mode would match, so don't leave another one in its bootloader).
find_board() {
  arduino-cli board list --format json | python3 -c '
import json, sys
for p in json.load(sys.stdin).get("detected_ports", []):
    props = p["port"].get("properties", {})
    vid, pid = props.get("vid", "").lower(), props.get("pid", "").lower()
    if vid == "0x239a" and pid in ("0x8113", "0x8114"): print(p["port"]["address"], "sketch"); break
    if vid == "0x303a": print(p["port"]["address"], "rom"); break'
}

REMEMBER_PATTERN="${REMEMBER_PATTERN:-1}"
echo "Building $SKETCH with REMEMBER_PATTERN=$REMEMBER_PATTERN"
arduino-cli compile -b "$FQBN" --output-dir "$BUILD" \
  --build-property "compiler.cpp.extra_flags=-DREMEMBER_PATTERN=$REMEMBER_PATTERN" "$SKETCH"

BOARD="$(find_board)"
if [ -z "$BOARD" ]; then
  echo ">>> No Feather ESP32-S3 found. Waiting ${WAIT_SECS}s: plug it in, or hold BOOT and tap RESET."
  for ((i = 0; i < WAIT_SECS; i++)); do BOARD="$(find_board)"; [ -n "$BOARD" ] && break; sleep 1; done
  [ -n "$BOARD" ] || { echo "No board appeared." >&2; exit 1; }
fi
read -r PORT MODE <<< "$BOARD"

if [ "$MODE" = "rom" ]; then
  echo "Board in ROM bootloader on $PORT, flashing with esptool..."
  "$ESPTOOL" --chip esp32s3 -p "$PORT" --before no-reset --after hard-reset \
    write-flash -z 0x0 "$BUILD/$(basename "$SKETCH").ino.merged.bin"
  echo "If the sketch doesn't start, press RESET."
else
  echo "Board on $PORT, uploading via arduino-cli..."
  arduino-cli upload -b "$FQBN" -p "$PORT" --input-dir "$BUILD" "$SKETCH"
fi
