#!/bin/bash
# Compile and upload a device's firmware.
# Usage: ./flash.sh <device>        a folder in devices/, e.g. ./flash.sh m4-teddy-tree
#        ./flash.sh <sketch_dir>    any other sketch, e.g. ./flash.sh tools/neotest
# Env:   REMEMBER_PATTERN=0         build without remembering the chosen pattern
#        WAIT_SECS=600              how long to wait for the board to appear (default 60)
#        BOARD=FEATHER_M0           for a sketch without a `#define LIGHTS_BOARD` line
#        COMPILE_ONLY=1             just build
#
# The board type comes from the sketch's `#define LIGHTS_BOARD` line (FEATHER_M0, FEATHER_M4,
# FEATHER_ESP32S2, FEATHER_ESP32S3, FEATHER_RP2040, FEATHER_ESP32). Only a board of that type is picked, by its USB IDs.
#
# Normal case: a sketch is running, and arduino-cli resets the board into its bootloader
# itself (1200-baud touch). A board already in its bootloader is flashed directly:
#   M0/M4: double-tap RESET (bootloader), flashed with bossac.
#   ESP32-S2/S3: hold BOOT and tap RESET (ROM bootloader), flashed with esptool.
#   RP2040: hold BOOTSEL and tap RESET (an RPI-RP2 drive appears), the UF2 is copied to it.
#   HUZZAH32 (ESP32): no separate bootloader mode; its serial chip resets it into the ROM
#   bootloader for each upload.
# If no board is found, it waits for one.
set -euo pipefail
cd "$(dirname "$0")"

ARG="${1:-}"
if [ -z "$ARG" ]; then
  echo "Usage: ./flash.sh <device>   (devices: $(ls devices | tr '\n' ' '))" >&2
  exit 1
fi
if [ -d "devices/$ARG" ]; then SKETCH="devices/$ARG"; else SKETCH="${ARG%/}"; fi
NAME="$(basename "$SKETCH")"
INO="$SKETCH/$NAME.ino"
[ -f "$INO" ] || { echo "No sketch at $INO" >&2; exit 1; }

BOARD="${BOARD:-$(sed -n 's/^#define LIGHTS_BOARD[[:space:]]\{1,\}\([A-Z0-9_]*\).*/\1/p' "$INO" | head -1)}"
CHIP=""  # esptool chip name, ESP32 boards only
case "$BOARD" in
  FEATHER_M0)
    FQBN="adafruit:samd:adafruit_feather_m0"; LABEL="Feather M0"
    SKETCH_PIDS="0x800b"; BOOT_PIDS="0x000b 0x0015"; OFFSET=0x2000 ;;
  FEATHER_M4)
    FQBN="adafruit:samd:adafruit_feather_m4"; LABEL="Feather M4"
    SKETCH_PIDS="0x8022 0x8026"; BOOT_PIDS="0x0022"; OFFSET=0x4000 ;;
  FEATHER_ESP32S3)
    FQBN="esp32:esp32:adafruit_feather_esp32s3_nopsram"; LABEL="Feather ESP32-S3"
    SKETCH_PIDS="0x8113 0x8114"; BOOT_PIDS=""; CHIP=esp32s3 ;;  # ROM bootloader: Espressif VID, below
  FEATHER_ESP32S2)
    FQBN="esp32:esp32:adafruit_feather_esp32s2"; LABEL="Feather ESP32-S2"
    SKETCH_PIDS="0x80eb 0x80ec"; BOOT_PIDS=""; CHIP=esp32s2 ;;  # likewise
  FEATHER_RP2040)
    FQBN="rp2040:rp2040:adafruit_feather"; LABEL="Feather RP2040"
    SKETCH_PIDS="0x80f1 0x81f1 0xc0f1 0xc1f1"; BOOT_PIDS="" ;;  # bootloader: a USB drive, below
  FEATHER_ESP32)
    FQBN="esp32:esp32:featheresp32"; LABEL="HUZZAH32 ESP32 Feather"
    # Its USB serial chip's IDs (VID:PID): Silicon Labs CP2104, or WCH CH9102 on newer boards.
    # Other gadgets use these chips too, so leave only one of them plugged in.
    SKETCH_PIDS="0x10c4:0xea60 0x1a86:0x55d4"; BOOT_PIDS="" ;;
  *)
    echo "No known '#define LIGHTS_BOARD' in $INO (got '$BOARD'). Set BOARD=FEATHER_M0|FEATHER_M4|FEATHER_ESP32S2|FEATHER_ESP32S3|FEATHER_RP2040|FEATHER_ESP32." >&2
    exit 1 ;;
esac
BUILD="build/$NAME"
WAIT_SECS="${WAIT_SECS:-60}"

FLAGS=""
[ -n "${REMEMBER_PATTERN:-}" ] && FLAGS="$FLAGS -DREMEMBER_PATTERN=$REMEMBER_PATTERN"
echo "Building $SKETCH for $LABEL${FLAGS:+ with$FLAGS}"
arduino-cli compile -b "$FQBN" --library lib/Lights --output-dir "$BUILD" \
  --build-property "compiler.cpp.extra_flags=$FLAGS" "$SKETCH"
[ -n "${COMPILE_ONLY:-}" ] && exit 0

# Prints "<port> <mode>" for a board of this type, mode = sketch | boot | rom | uf2. Sketch and
# bootloader modes match Adafruit's VID plus this board's PIDs (or the VID:PID given), so another kind of
# Feather is never picked. An ESP32's ROM bootloader shows up as Espressif's generic
# VID 0x303A (any ESP32 in that mode would match, so don't leave another one in it).
# An RP2040's BOOTSEL bootloader has no serial port: it's a USB drive named RPI-RP2.
UF2_DRIVE=/Volumes/RPI-RP2
find_board() {
  if [ "$BOARD" = FEATHER_RP2040 ] && [ -d "$UF2_DRIVE" ]; then echo "$UF2_DRIVE uf2"; return; fi
  arduino-cli board list --format json | SKETCH_PIDS="$SKETCH_PIDS" BOOT_PIDS="$BOOT_PIDS" \
    ESP32="${CHIP:+1}" python3 -c '
import json, os, sys
ids = lambda name: [i if ":" in i else "0x239a:" + i for i in os.environ[name].split()]
sketch, boot = ids("SKETCH_PIDS"), ids("BOOT_PIDS")
for p in json.load(sys.stdin).get("detected_ports", []):
    props = p["port"].get("properties", {})
    vid, pid = props.get("vid", "").lower(), props.get("pid", "").lower()
    if vid + ":" + pid in sketch: print(p["port"]["address"], "sketch"); break
    if vid + ":" + pid in boot: print(p["port"]["address"], "boot"); break
    if vid == "0x303a" and os.environ["ESP32"]: print(p["port"]["address"], "rom"); break'
}

BOARD_PORT="$(find_board)"
if [ -z "$BOARD_PORT" ]; then
  echo ">>> No $LABEL found. Waiting ${WAIT_SECS}s: plug it in (or put it in its bootloader)."
  for ((i = 0; i < WAIT_SECS; i++)); do BOARD_PORT="$(find_board)"; [ -n "$BOARD_PORT" ] && break; sleep 1; done
  [ -n "$BOARD_PORT" ] || { echo "No board appeared." >&2; exit 1; }
fi
read -r PORT MODE <<< "$BOARD_PORT"

case "$MODE" in
  boot)
    BOSSAC="$(ls -d "$HOME"/Library/Arduino15/packages/adafruit/tools/bossac/*/ | tail -1)bossac"
    echo "Board in bootloader on $PORT, flashing with bossac..."
    "$BOSSAC" --port="$(basename "$PORT")" -U -i --offset=$OFFSET -w -v "$BUILD/$NAME.ino.bin" -R ;;
  rom)
    ESPTOOL="$(ls -d "$HOME"/Library/Arduino15/packages/esp32/tools/esptool_py/*/ | tail -1)esptool"
    echo "Board in ROM bootloader on $PORT, flashing with esptool..."
    "$ESPTOOL" --chip "$CHIP" -p "$PORT" --before no-reset --after hard-reset \
      write-flash -z 0x0 "$BUILD/$NAME.ino.merged.bin"
    echo "If the sketch doesn't start, press RESET." ;;
  uf2)
    echo "Board in BOOTSEL bootloader ($PORT), copying the UF2..."
    # The drive can vanish as the board reboots at the end of the copy: only a failure
    # with the drive still there is a real one.
    if ! cp -X "$BUILD/$NAME.ino.uf2" "$PORT/" 2>/dev/null && [ -d "$PORT" ]; then
      echo "Copying to $PORT failed." >&2; exit 1
    fi
    echo "Done: it reboots into the sketch." ;;
  *)
    echo "Board on $PORT, uploading via arduino-cli..."
    arduino-cli upload -b "$FQBN" -p "$PORT" --input-dir "$BUILD" "$SKETCH" ;;
esac
