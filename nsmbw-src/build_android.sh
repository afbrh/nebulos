#!/bin/sh
# Cross-builds the NSMBW runtime for Android arm64 (Nebulos core-nsmbw). Needs generated_nsmbw-E2/ (made from your own disc, git-ignored).
set -eu
R=$(cd "$(dirname "$0")" && pwd)
SDK=$HOME/Library/Android/sdk
NDK=$SDK/ndk/29.0.14206865
export PATH="$SDK/cmake/3.31.6/bin:$HOME/.cargo/bin:$PATH"
D=$HOME/Desktop/claude/prime-research/echoes-core-src/build/android-deps
SDLP=$HOME/Desktop/claude/botwrecomp-src/android/deps/out-static
B=$R/build-android
[ -f $B/build.ninja ] || cmake -S $R/runtime -B $B -G Ninja -DCMAKE_MAKE_PROGRAM=/opt/homebrew/bin/ninja \
 -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-30 -DANDROID_STL=c++_static \
 -DCMAKE_BUILD_TYPE=Release -DNEBULOS_VPAD_SOURCE=$R/../recomp-common/src/main/cpp/recomp_vpad.c -DMKW_BUILD_MKW=OFF -DMKW_BUILD_NSMBW=ON -DNSMBW_GAME_VERSION=E2 \
 -DNSMBW_SHARD_MANIFEST=$R/generated_nsmbw-E2/build_shards/shards.cmake \
 -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=BOTH -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=BOTH -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=BOTH -DCMAKE_DISABLE_FIND_PACKAGE_absl=ON -DBUILD_SHARED_LIBS=OFF -DAURORA_SDL3_PROVIDER=system -DCMAKE_PREFIX_PATH=$SDLP \
 -DAURORA_DAWN_PROVIDER=package -DAURORA_DAWN_LINKAGE=static \
 \
 -DFETCHCONTENT_SOURCE_DIR_ABSEIL-CPP=$D/abseil-cpp -DFETCHCONTENT_SOURCE_DIR_FMT=$D/fmt -DFETCHCONTENT_SOURCE_DIR_FREETYPE=$D/freetype \
 -DFETCHCONTENT_SOURCE_DIR_IMGUI=$D/imgui -DFETCHCONTENT_SOURCE_DIR_PNG=$D/png -DFETCHCONTENT_SOURCE_DIR_SQLITE3=$D/sqlite3 \
 -DFETCHCONTENT_SOURCE_DIR_TRACY=$D/tracy -DFETCHCONTENT_SOURCE_DIR_XXHASH=$D/xxhash -DFETCHCONTENT_SOURCE_DIR_ZSTD=$D/zstd
cmake --build $B --target "${1:-NSMBWGame}" --parallel 10
