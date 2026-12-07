#!/bin/sh
# Strips the Android build of the runtime + game into nebulos-jniLibs/arm64-v8a (packed by core-nsmbw) and adds the disc extractor.
set -eu
H=$(cd "$(dirname "$0")" && pwd)
NDKBIN=$HOME/Library/Android/sdk/ndk/29.0.14206865/toolchains/llvm/prebuilt/darwin-x86_64/bin
O=$H/nebulos-jniLibs/arm64-v8a; mkdir -p $O
$NDKBIN/llvm-strip --strip-unneeded -o $O/libnsmbw_main.so $H/build-android/libnsmbw_main.so
cp "${NODTOOL:-/private/tmp/claude-501/nodtool-target/aarch64-linux-android/release/nodtool}" $O/libnodtool.so   # nod's nodtool built for aarch64-linux-android
ls -la $O
