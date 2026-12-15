#!/bin/bash
# Compile and upload a sketch to the Pro Micro (ATmega32u4, Leonardo-compatible).
# Usage: ./flash.sh [sketch_dir]   (default: lights)
#
# If the board is already on USB (sketch running with USB serial), arduino-cli
# resets it into the bootloader itself. If not, plug in / reset the board while
# this script waits: it catches the ~8s bootloader window and uploads with avrdude.
set -euo pipefail
cd "$(dirname "$0")"

SKETCH="${1:-lights}"
FQBN="arduino:avr:leonardo"
BUILD="build/$SKETCH"
AVRDUDE_DIR="$(ls -d "$HOME"/Library/Arduino15/packages/arduino/tools/avrdude/*/ | tail -1)"
WAIT_SECS="${WAIT_SECS:-60}"

# First USB serial port belonging to an Arduino (0x2341) or SparkFun (0x1B4F) board, so a
# Feather or other device plugged in at the same time is never picked.
find_port() {
  arduino-cli board list --format json | python3 -c '
import json, sys
for p in json.load(sys.stdin).get("detected_ports", []):
    if p["port"].get("properties", {}).get("vid", "").lower() in ("0x2341", "0x1b4f"):
        print(p["port"]["address"]); break'
}

arduino-cli compile -b "$FQBN" --output-dir "$BUILD" "$SKETCH"
HEX="$BUILD/$(basename "$SKETCH").ino.hex"

PORT="$(find_port)"
if [ -n "$PORT" ]; then
  echo "Board on $PORT, uploading via arduino-cli..."
  arduino-cli upload -b "$FQBN" -p "$PORT" --input-dir "$BUILD" "$SKETCH"
  exit 0
fi

usb_pid() {  # idProduct of the first Arduino-vendor (0x2341) USB device
  ioreg -p IOUSB -l -w0 | awk '/\+-o/{p="";v=""} /"idProduct"/{p=$NF} /"idVendor"/{v=$NF} p!="" && v=="9025"{print p; exit}'
}
wait_port() {  # wait_port <tenths> -> prints port
  for ((i = 0; i < $1; i++)); do
    local p; p="$(find_port)"; [ -n "$p" ] && { echo "$p"; return 0; }
    sleep 0.1
  done
  return 1
}
avr_upload() {
  "$AVRDUDE_DIR/bin/avrdude" -C "$AVRDUDE_DIR/etc/avrdude.conf" \
    -p atmega32u4 -c avr109 -P "$1" -b 57600 -D -U "flash:w:$HEX:i"
}

echo ">>> Waiting up to ${WAIT_SECS}s: plug in the board, or short RST-GND (twice quickly) now."
PORT="$(wait_port $((WAIT_SECS * 10)))" || { echo "No board appeared." >&2; exit 1; }
PID="$(usb_pid)"
if [ "$PID" = "54" ]; then  # 0x0036: Caterina bootloader
  echo "Bootloader on $PORT, uploading..."
else
  # A sketch is running (often only briefly): 1200-baud touch reboots it into the bootloader.
  echo "Sketch (pid $PID) on $PORT, sending 1200-baud reset..."
  stty -f "$PORT" 1200 || true
  for ((i = 0; i < 50; i++)); do [ -z "$(find_port)" ] && break; sleep 0.1; done
  PORT="$(wait_port 80)" || { echo "Bootloader never appeared." >&2; exit 1; }
  echo "Bootloader on $PORT, uploading..."
  sleep 0.3
fi
avr_upload "$PORT"
