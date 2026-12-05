#!/bin/bash
# Builds the God of War recomp runtime for Android from ../../gowport-work/PS2Recomp (see gowport-work/build-android; GLES port + Nebulos embed layer)
# and stages it for :core-gow:
#   native/gamelib/libps2EntryRunner.so   the game (recompiled code + runtime + GLES renderer), stripped. NOT packed into the APK: the Mac builder stages it onto the device
#   src/main/jniLibs/arm64-v8a/libc++_shared.so   its C++ runtime
# The recompiled game code is generated from the user's disc by the recompiler (gowport-work/PS2Recomp/build) into ps2xRuntime/src/runner.
set -e
HERE="$(cd "$(dirname "$0")/.." && pwd)"
WORK="${GOW_WORK:-$HOME/Desktop/claude/gowport-work}"
NDK="${ANDROID_HOME:-$HOME/Library/Android/sdk}/ndk/28.2.13676358"
BIN="$NDK/toolchains/llvm/prebuilt/darwin-x86_64"
B="$WORK/build-android"
[ -f "$B/build.ninja" ] || { echo "no $B: configure it first (core-gow/README-gow.md)"; exit 1; }
LIBS="$HERE/src/main/jniLibs/arm64-v8a"; mkdir -p "$LIBS"
ninja -C "$B" ps2xRuntime/libps2EntryRunner.so -j"${JOBS:-6}"
mkdir -p "$HERE/native/gamelib"; "$BIN/bin/llvm-strip" --strip-unneeded -o "$HERE/native/gamelib/libps2EntryRunner.so" "$B/ps2xRuntime/libps2EntryRunner.so"
cp "$BIN/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so" "$LIBS/"
ls -la "$LIBS" "$HERE/native/gamelib"
