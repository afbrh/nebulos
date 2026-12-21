#!/bin/bash
# Builds one snesrev port as a static library for the iOS simulator and the iPhone: snescore/build-ios.sh <zelda3|smw|sm>
# Output: snescore/build/<game>/<sim|device>/lib<game>core.a. The library only exports its own prefixed nbs functions, so the three can sit in one app.
set -e
G="${1:?game: zelda3 | smw | sm}"
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$HERE/../.."
case $G in
  zelda3) SRC="$ROOT/zelda3-src"; P=nbz3_; WRAP=nebulos/nb_zelda3.c; EXTRA="third_party/opus-1.3.1-stripped/opus_decoder_amalgam.c"; DIRS="src snes";;
  smw)    SRC="$ROOT/smw-src";    P=nbsmw_; WRAP=nebulos/nb_smw.c;    EXTRA=""; DIRS="smb1 smbll src src/snes";;
  sm)     SRC="$ROOT/sm-snes-src"; P=nbsm_; WRAP=nebulos/nb_sm.c;     EXTRA=""; DIRS="src src/snes";;
esac
for T in sim device; do
  SDK=iphonesimulator; [ $T = device ] && SDK=iphoneos
  MIN=-mios-version-min=17.0; [ $T = sim ] && MIN=-mios-simulator-version-min=17.0
  B="$HERE/build/$G/$T"; rm -rf "$B"; mkdir -p "$B/o"
  FILES=""
  for d in $DIRS; do for f in "$SRC/$d"/*.c; do
    case "$(basename $f)" in main.c|opengl.c|glsl_shader.c) continue;; esac
    FILES="$FILES $f"
  done; done
  for f in $FILES $SRC/$EXTRA $SRC/$WRAP; do
    [ -f "$f" ] || continue
    xcrun --sdk $SDK clang -arch arm64 $MIN -O2 -w -DNEBULOS -DNBS_PREFIX=$P -fno-strict-aliasing -fwrapv -I"$SRC" -I"$SRC/src" -I"$SRC/nebulos/deps/SDL2/include" \
      -I"$SRC/third_party/opus-1.3.1-stripped" -c "$f" -o "$B/o/$(echo ${f#$SRC/} | tr '/' '_').o"
  done
  echo "_${P}open" > "$B/exports.txt"
  for n in close error width height run_frame audio save_state load_state flush_save; do echo "_${P}$n" >> "$B/exports.txt"; done
  xcrun --sdk $SDK ld -r -arch arm64 -exported_symbols_list "$B/exports.txt" -o "$B/${G}core.o" "$B"/o/*.o
  libtool -static -o "$B/lib${G}core.a" "$B/${G}core.o" 2>/dev/null
  echo "built $B/lib${G}core.a"
done
