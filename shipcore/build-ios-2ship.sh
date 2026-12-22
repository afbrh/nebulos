#!/bin/bash
# Builds 2 Ship 2 Harkinian (Majora's Mask) for iOS and packs it into one library: shipcore/build/2ship-<sim|device>/lib2shipcore.a
set -e
cd "$(dirname "$0")"
SRC=$(cd ../../twoship-src && pwd)
KIND=${1:-sim}
if [ "$KIND" = sim ]; then SYSROOT=iphonesimulator; PLAT=ios-simulator; else SYSROOT=iphoneos; PLAT=ios; fi
if [ "$KIND" = sim ]; then B=$SRC/build-ios; else B=$SRC/build-ios-$KIND; fi
# Two engines in one app: the Objective-C class names of 2Ship's copy are renamed so they do not clash with Ship of Harkinian's copy
RENAME=$(cat objc-rename-2ship.txt)
if [ ! -f $B/build.ninja ]; then
  cmake -S $SRC -B $B -G Ninja -DNEBULOS_IOS=ON -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=$SYSROOT -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=16.0 -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DCMAKE_CXX_FLAGS="-DFMT_CONSTEVAL= -D__IOS__ $RENAME" -DCMAKE_C_FLAGS="-D__IOS__ -fno-common $RENAME" -DCMAKE_OBJCXX_FLAGS="-D__IOS__ $RENAME" -DCMAKE_OBJC_FLAGS="-D__IOS__ $RENAME"
fi
ninja -C $B 2ship
OUT=build/2ship-$KIND
mkdir -p $OUT
LIBS=$(find $B -name "*.a" ! -name "libSDL2main.a" ! -name "lib2ship.a" | tr '\n' ' ')
echo '_nb2s_*' > build/exports2.txt
xcrun --sdk $SYSROOT ld -r -arch arm64 -platform_version $PLAT 16.0 16.0 -o $OUT/2shipcore.o \
  -exported_symbols_list build/exports2.txt -force_load $B/mm/lib2ship.a $LIBS 2>&1 | grep -v "warning" || true
rm -f $OUT/lib2shipcore.a
ar rcs $OUT/lib2shipcore.a $OUT/2shipcore.o
rm $OUT/2shipcore.o
ls -la $OUT/lib2shipcore.a
