#!/bin/bash
# Android arm64 build of the Wind Waker port (Nebulos core-tww): configure once, build, strip into nebulos-jniLibs.
set -e
cd "$(dirname "$0")"
NDK=$HOME/Library/Android/sdk/ndk/29.0.14206865
SDLP=${SDL_PREFIX:-$HOME/Desktop/claude/botwrecomp-src/android/deps/out-static}   # SDL3 built with Nebulos's Java package (com.noryan.recompsdl)
[ -f build/android/build.ninja ] || cmake -S . -B build/android -G Ninja -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-30 \
  -DCMAKE_BUILD_TYPE=Release -DWW_VERSION=GZLE01 -DCMAKE_DISABLE_FIND_PACKAGE_PkgConfig=ON -DCMAKE_DISABLE_FIND_PACKAGE_SQLite3=ON \
  -DAURORA_SDL3_PROVIDER=system -DCMAKE_FIND_ROOT_PATH=$SDLP -DCMAKE_PREFIX_PATH=$SDLP \
  -DNEBULOS_VPAD_SOURCE=$(pwd)/../recomp-common/src/main/cpp/recomp_vpad.c
cmake --build build/android --target wwpc -j 10
mkdir -p nebulos-jniLibs/arm64-v8a
$NDK/toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip --strip-unneeded -o nebulos-jniLibs/arm64-v8a/libwwpc_main.so build/android/libwwpc_main.so
ls -la nebulos-jniLibs/arm64-v8a/libwwpc_main.so
