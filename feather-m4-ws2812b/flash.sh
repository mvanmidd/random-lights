#!/bin/bash
# Compile and upload a sketch to the Adafruit Feather M4 Express (SAMD51).
# Usage: ./flash.sh [sketch_dir]   (default: lights)
#        REMEMBER_PATTERN=0 ./flash.sh   (lights/: don't save the last pattern choice across
#                                         power-downs; see lights.ino)
#
# Normal case: a sketch is running, and arduino-cli resets the board into its
# bootloader itself (1200-baud touch). If the board is already in the bootloader
# (double-tap RESET: the red LED pulses), this flashes it directly with bossac.
# If no board is found, it waits for one.
set -euo pipefail
cd "$(dirname "$0")"

SKETCH="${1:-lights}"
FQBN="adafruit:samd:adafruit_feather_m4"
BUILD="build/$SKETCH"
BOSSAC="$(ls -d "$HOME"/Library/Arduino15/packages/adafruit/tools/bossac/*/ | tail -1)bossac"
WAIT_SECS="${WAIT_SECS:-60}"

# Prints "<port> <mode>" for the Feather M4, mode = sketch | boot. Matches Adafruit's VID
# plus the M4's PIDs, so another Adafruit board (e.g. the M0 or an ESP32 Feather) is never picked.
find_board() {
  arduino-cli board list --format json | python3 -c '
import json, sys
for p in json.load(sys.stdin).get("detected_ports", []):
    props = p["port"].get("properties", {})
    if props.get("vid", "").lower() != "0x239a": continue
    pid = props.get("pid", "").lower()
    if pid in ("0x8022", "0x8026"): print(p["port"]["address"], "sketch"); break
    if pid == "0x0022": print(p["port"]["address"], "boot"); break'
}

REMEMBER_PATTERN="${REMEMBER_PATTERN:-1}"
echo "Building $SKETCH with REMEMBER_PATTERN=$REMEMBER_PATTERN"
arduino-cli compile -b "$FQBN" --output-dir "$BUILD" \
  --build-property "compiler.cpp.extra_flags=-DREMEMBER_PATTERN=$REMEMBER_PATTERN" "$SKETCH"

BOARD="$(find_board)"
if [ -z "$BOARD" ]; then
  echo ">>> No Feather M4 found. Waiting ${WAIT_SECS}s: plug it in, or double-tap RESET."
  for ((i = 0; i < WAIT_SECS; i++)); do BOARD="$(find_board)"; [ -n "$BOARD" ] && break; sleep 1; done
  [ -n "$BOARD" ] || { echo "No board appeared." >&2; exit 1; }
fi
read -r PORT MODE <<< "$BOARD"

if [ "$MODE" = "boot" ]; then
  echo "Board in bootloader on $PORT, flashing with bossac..."
  "$BOSSAC" --port="$(basename "$PORT")" -U -i --offset=0x4000 -w -v \
    "$BUILD/$(basename "$SKETCH").ino.bin" -R
else
  echo "Board on $PORT, uploading via arduino-cli..."
  arduino-cli upload -b "$FQBN" -p "$PORT" --input-dir "$BUILD" "$SKETCH"
fi
