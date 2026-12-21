#!/bin/bash
# Send a command string to the board over serial and print any reply.
# Usage: ./send.sh B     (hold Christmas pattern B)
#        ./send.sh x     (resume rotating the Christmas patterns)
#        ./send.sh '?'   (device settings and current pattern)
# With several boards plugged in, pick one with PORT=/dev/cu.usbmodemXXXX.
PORT="${PORT:-$(ls /dev/cu.usbmodem* 2>/dev/null | head -1)}"
[ -n "$PORT" ] || { echo "No board found." >&2; exit 1; }
exec 3<>"$PORT"
stty -f "$PORT" 115200 raw -echo
printf '%s' "$1" >&3
while IFS= read -r -t 1 line <&3; do echo "$line"; done
exit 0
