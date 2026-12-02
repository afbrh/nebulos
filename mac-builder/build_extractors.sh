#!/bin/sh
# Builds the Mac versions of the extractors the builder needs. Output: $WORK/tools/.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=${NEBULOS_SOURCES:-$(cd "$HERE/../.." && pwd)}   # the folder that holds the sibling source checkouts
WORK=${NEBULOS_BUILDER_WORK:-$SRC/nebulos-mac-builder-work}
OUT=$WORK/tools
mkdir -p "$OUT/obj"

# Twilight Princess HD: wwhd-extract (tphd-src/tools/wudextract), with zstd compiled in so it needs no installed library.
T=$SRC/tphd-src/tools/wudextract
ZSTD=${ZSTD_SOURCE:-$SRC/mp3-src/build-android/_deps/zstd-src}/lib
rm -f "$OUT/obj"/*.o
for f in "$ZSTD"/common/*.c "$ZSTD"/decompress/*.c; do
  cc -O2 -DZSTD_DISABLE_ASM -I"$ZSTD" -I"$ZSTD/common" -c "$f" -o "$OUT/obj/$(basename "$f" .c).o"
done
c++ -std=c++20 -O2 -I"$T" -I"$ZSTD" "$T/crypto.cpp" "$T/wwhd_extract.cpp" "$T/zarchive.cpp" "$OUT/obj"/*.o -o "$OUT/wwhd-extract"
echo "built $OUT/wwhd-extract"
bash "$HERE/tools/otherm_extract/build.sh" "$OUT/otherm_extract"
bash "$HERE/tools/snes_assets/build.sh" "$OUT/snes_assets"
