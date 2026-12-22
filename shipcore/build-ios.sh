#!/bin/bash
# Builds Ship of Harkinian (OoT) for iOS and packs it into one library for the Nebulos app: shipcore/build/<sim|device>/libshipcore.a
# Usage: shipcore/build-ios.sh [sim]      (device: not done yet)
set -e
cd "$(dirname "$0")"
ROOT=$(pwd)
SRC=$ROOT/../../shipwright-src
KIND=${1:-sim}
if [ "$KIND" = sim ]; then SYSROOT=iphonesimulator; PLAT=ios-simulator; else SYSROOT=iphoneos; PLAT=ios; fi
B=$SRC/build-ios-$KIND
if [ "$KIND" = sim ] && [ -d $SRC/build-ios ] && [ ! -d $B ]; then B=$SRC/build-ios; fi
if [ ! -f $B/build.ninja ]; then
  cmake -S $SRC -B $B -G Ninja -DNEBULOS_IOS=ON -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=$SYSROOT -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=16.0 -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DCMAKE_CXX_FLAGS="-DFMT_CONSTEVAL= -D__IOS__" -DCMAKE_C_FLAGS="-D__IOS__ -fno-common" -DCMAKE_OBJCXX_FLAGS="-D__IOS__"
fi
ninja -C $B soh
mkdir -p build/$KIND
LIBS=$(find $B -name "*.a" ! -name "libSDL2main.a" ! -name "libsoh.a" | tr '\n' ' ')
cat > build/exports.txt <<X
_nbsoh_*
X
# one relocatable object: only the nbsoh_* functions stay visible, so nothing clashes with the other cores' libraries
xcrun --sdk $SYSROOT ld -r -arch arm64 -platform_version $PLAT 16.0 16.0 -o build/$KIND/shipcore.o \
  -exported_symbols_list build/exports.txt -force_load $B/soh/libsoh.a $LIBS 2>&1 | grep -v "warning" || true
rm -f build/$KIND/libshipcore.a
ar rcs build/$KIND/libshipcore.a build/$KIND/shipcore.o
rm build/$KIND/shipcore.o
ls -la build/$KIND/libshipcore.a
