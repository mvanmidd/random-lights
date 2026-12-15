#!/bin/bash
# Print serial output from the board for N seconds (default 5).
# (arduino-cli monitor needs an interactive TTY, so this reads the port directly.)
# Usage: ./monitor.sh [seconds] [baud]   (override port with PORT=/dev/cu.xxx)
SECS="${1:-5}"; BAUD="${2:-115200}"
PORT="${PORT:-$(ls /dev/cu.usbmodem* 2>/dev/null | head -1)}"
[ -n "$PORT" ] || { echo "No board found." >&2; exit 1; }
exec 3<>"$PORT"
stty -f "$PORT" "$BAUD" raw -echo
end=$(( $(date +%s) + SECS ))
while [ "$(date +%s)" -lt "$end" ]; do IFS= read -r -t 1 line <&3 && echo "$line"; done
exit 0
