#!/bin/bash
# Builds libgbacore.a (mGBA + nb_gba.c) for the iOS simulator and the iPhone. Needs ../mgba-src (git clone https://github.com/mgba-emu/mgba) and Xcode.
# Output: gbacore/build/<sim|device>/libgbacore.a
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; SRC="$HERE/../../mgba-src"; [ -d "$SRC" ] || SRC="$HERE/../mgba-src"
for T in sim device; do
  SDK=iphonesimulator; [ $T = device ] && SDK=iphoneos
  B="$HERE/build/$T"; mkdir -p "$B"
  [ -f "$B/build.ninja" ] || cmake -G Ninja -S "$SRC" -B "$B" -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=$SDK -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=17.0 -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_STATIC=ON -DBUILD_SHARED=OFF -DBUILD_QT=OFF -DBUILD_SDL=OFF -DBUILD_GL=OFF -DBUILD_GLES2=OFF -DBUILD_GLES3=OFF -DUSE_EPOXY=OFF -DUSE_FFMPEG=OFF -DUSE_ZLIB=ON -DUSE_MINIZIP=OFF -DUSE_PNG=OFF \
    -DUSE_LIBZIP=OFF -DUSE_SQLITE3=OFF -DUSE_ELF=OFF -DUSE_LUA=OFF -DUSE_JSON_C=OFF -DUSE_FREETYPE=OFF -DUSE_LZMA=OFF -DUSE_DISCORD_RPC=OFF -DENABLE_SCRIPTING=OFF -DENABLE_DEBUGGERS=OFF \
    -DENABLE_GDB_STUB=OFF -DUSE_EDITLINE=OFF -DBUILD_LTO=OFF >/dev/null
  ninja -C "$B" mgba >/dev/null
  SYSROOT=$(xcrun --sdk $SDK --show-sdk-path)
  MIN=-mios-version-min=17.0; [ $T = sim ] && MIN=-mios-simulator-version-min=17.0
  xcrun --sdk $SDK clang -arch arm64 $MIN -isysroot "$SYSROOT" -O2 -DENABLE_VFS -DENABLE_VFS_FD -DENABLE_DIRECTORIES -DM_CORE_GB -DM_CORE_GBA -DUSE_ZLIB -DUSE_PTHREADS -D_DARWIN_C_SOURCE -c "$HERE/nb_gba.c" -o "$B/nb_gba.o" -I"$SRC/include" -I"$B/include"
  libtool -static -o "$B/libgbacore.a" "$B/libmgba.a" "$B/nb_gba.o" 2>/dev/null
  echo "built $B/libgbacore.a"
done
