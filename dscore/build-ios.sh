#!/bin/bash
# Builds one recompiled DS game for the iOS simulator and the iPhone: dscore/build-ios.sh <ph|st> <path to the game's .nds>
# PERSONAL BUILD: the library holds game code recompiled from your ROM (never commit dscore/build, never publish it).
# Needs ../ph-src (Phantom Hourglass port) or ../st-src (Spirit Tracks port), cmake, ninja, Xcode. Output: dscore/build/<game>/<sim|device>/lib<game>core.a
set -e
G="${1:?game: ph | st}"; ROM="$2"
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$HERE/../.."
case $G in
  ph) SRC="$ROOT/ph-src"; P=nbph_; CFG=azee; ZERO=1;;
  st) SRC="$ROOT/st-src"; P=nbst_; CFG=bkie; ZERO=1;;
esac
OUT="$HERE/build/$G"; mkdir -p "$OUT"
# (without a ROM path: only the libraries are rebuilt, from the game C made before)
if [ -n "$ROM" ]; then
# 1. the recompiler (on this Mac), then the game's C from the ROM (the unused header area zeroed, as the port's list has it)
cmake -G Ninja -S "$SRC" -B "$OUT/host" -DCMAKE_BUILD_TYPE=Release -DFFCC_BUILD_GAME=OFF -DFFCC_BUILD_TESTS=OFF >/dev/null
ninja -C "$OUT/host" ntr-recomp >/dev/null
python3 - "$ROM" "$OUT/rom-zeroed.nds" <<'PY'
import sys
b=bytearray(open(sys.argv[1],'rb').read()); b[0x200:0x4000]=bytes(0x3E00); open(sys.argv[2],'wb').write(b)
PY
CFGDIR=""
# the recompiler checks the ROM against the port's list: the file as it is, then with the unused header area (0x200-0x4000) zeroed; every config is tried
for R in "$ROM" "$OUT/rom-zeroed.nds"; do
  for c in "$SRC"/frontend/config/*; do
    rm -rf "$OUT/gen"; if "$OUT/host/recompiler/ntr-recomp" --rom "$R" --config "$c" --out "$OUT/gen" --report "$OUT/report.txt" >/dev/null 2>&1; then CFGDIR="$c"; break 2; fi
  done
done
[ -f "$OUT/gen/func_table.c" ] || { echo "the recompiler could not use this ROM"; exit 1; }
echo "recompiled with $(basename "$CFGDIR")"
fi
for T in sim device; do
  SDK=iphonesimulator; [ $T = device ] && SDK=iphoneos
  B="$OUT/$T"
  cmake -G Ninja -S "$HERE" -B "$B" -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=$SDK -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=17.0 -DCMAKE_BUILD_TYPE=Release \
    -DPORT_SRC="$SRC" -DGAME_GEN="$OUT/gen" -DGAME_ID=$G -DNBD_PREFIX=$P >/dev/null
  ninja -C "$B" ${G}_wrap >/dev/null
  printf "_${P}open\n_${P}set_scale\n_${P}scale\n_${P}close\n_${P}error\n_${P}width\n_${P}height\n_${P}fps\n_${P}run_frame\n_${P}audio\n_${P}mic\n_${P}lid\n_${P}stick\n_${P}save_state\n_${P}load_state\n" > "$B/exports.txt"
  PV="ios 17.0 17.0"; [ $T = sim ] && PV="ios-simulator 17.0 17.0"
  xcrun --sdk $SDK ld -r -arch arm64 -platform_version $PV -all_load -exported_symbols_list "$B/exports.txt" -o "$B/${G}core.o" \
    "$B/lib${G}_wrap.a" "$B/lib${G}_game.a" "$B/runtime/libntr_runtime.a" "$B/common/libntr_common.a" "$B/third_party/libmelonds_core.a" "$B/third_party/libmelonds_teakra.a"
  libtool -static -o "$B/lib${G}core.a" "$B/${G}core.o" 2>/dev/null
  mkdir -p "$OUT/$T-lib"; cp "$B/lib${G}core.a" "$OUT/$T-lib/"
  echo "built $OUT/$T-lib/lib${G}core.a"
done
