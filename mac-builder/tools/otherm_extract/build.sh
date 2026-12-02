#!/bin/bash
# Builds otherm_extract from otherm-src's own disc code and nod's C library (the one the Mac Galaxy 2 importer uses). Output: otherm_extract next to this file's work folder.
set -e
here=$(cd "$(dirname "$0")" && pwd)
src=${OTHERM_SRC:-$here/../../../../otherm-src}
nod=${NOD_SRC:-$here/../../../../nebulos-mac-builder-work/tools-src/nod}
out=${1:-$here/../../../../nebulos-mac-builder-work/tools/otherm_extract}
mkdir -p "$(dirname "$out")"
clang++ -std=c++17 -O2 -Dpread64=pread -Doff64_t=off_t -I"$here/stub" -I"$src/runtime/include" -I"$nod/nod-ffi/include" \
  "$here/main.cpp" "$src/runtime/src/android/nod_disc.cpp" "$src/runtime/src/disc_image.cpp" \
  "$nod/target/release/libnod.a" -framework CoreFoundation -framework Security -lresolv -lc++ -o "$out"
echo "built $out"
