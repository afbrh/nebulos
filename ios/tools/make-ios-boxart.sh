#!/bin/bash
# Converts the box-art masters (boxart-square/*.master.png) into the iOS app's cover files: <name>.jpg, 600 px wide.
# Copy the result into the app's folder with the Files app (On My iPhone > Nebulos > Nebulos > boxart > square), or into the simulator's container.
# Usage: ios/tools/make-ios-boxart.sh [out dir]   (default ~/Desktop/_Nebulos/ios-boxart/square)
HERE="$(cd "$(dirname "$0")/../.." && pwd)"; OUT="${1:-$HOME/Desktop/_Nebulos/ios-boxart/square}"; mkdir -p "$OUT"
for f in "$HERE"/boxart-square/*.master.png; do
  n=$(basename "$f" .master.png)
  sips -s format jpeg -s formatOptions 85 --resampleWidth 600 "$f" --out "$OUT/$n.jpg" >/dev/null 2>&1
done
ls "$OUT" | wc -l
