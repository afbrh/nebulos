#!/bin/bash
# Longshot only: FFmpeg for Android arm64 with the dav1d AV1 decoder (OoT's movies are AV1), dav1d linked into libavcodec.so.
# Same configuration as totkdroid-src/android/deps/build_ffmpeg_mac.sh plus AV1. Output: ./out/{lib,include}.
set -euo pipefail
cd "$(dirname "$0")"; A=$PWD
NDK=$HOME/Library/Android/sdk/ndk/30.0.16248370
TC=$NDK/toolchains/llvm/prebuilt/darwin-x86_64/bin; API=30
PFX=$A/prefix; rm -rf $PFX build-dav1d; mkdir -p $PFX
cat > cross.txt <<X
[binaries]
c = '$TC/aarch64-linux-android$API-clang'
ar = '$TC/llvm-ar'
strip = '$TC/llvm-strip'
[host_machine]
system = 'android'
cpu_family = 'aarch64'
cpu = 'armv8-a'
endian = 'little'
X
meson setup build-dav1d dav1d --cross-file cross.txt --prefix=$PFX --default-library=static -Db_pie=true \
  -Denable_tools=false -Denable_tests=false -Dc_args=-fPIC
ninja -C build-dav1d install
W=$HOME/totkrecompandroid-ffmpeg
rm -rf ffsrc && mkdir ffsrc && tar -xf $W/ffmpeg-9.0.2.tar.xz -C ffsrc --strip-components 1
cd ffsrc
export PKG_CONFIG_PATH=$PFX/lib/pkgconfig PKG_CONFIG_LIBDIR=$PFX/lib/pkgconfig
./configure --prefix=$A/ffprefix --enable-cross-compile --target-os=android --arch=aarch64 --cpu=armv8-a \
    --cc="$TC/aarch64-linux-android$API-clang" --cxx="$TC/aarch64-linux-android$API-clang++" \
    --nm="$TC/llvm-nm" --ar="$TC/llvm-ar" --ranlib="$TC/llvm-ranlib" --strip="$TC/llvm-strip" \
    --enable-shared --disable-static --enable-pic --pkg-config=pkg-config --pkg-config-flags=--static \
    --disable-autodetect --disable-programs --disable-doc --disable-network --disable-avdevice --disable-avfilter \
    --disable-everything --enable-libdav1d \
    --enable-protocol=file --enable-demuxer=matroska,mov \
    --enable-decoder=vp9,vp8,vorbis,opus,h264,aac,libdav1d --enable-parser=vp9,vp8,vorbis,opus,h264,aac,av1
sed -i '' -e 's/^SLIBNAME_WITH_MAJOR=.*/SLIBNAME_WITH_MAJOR=$(SLIBNAME)/' -e 's/^SLIBNAME_WITH_VERSION=.*/SLIBNAME_WITH_VERSION=$(SLIBNAME)/' \
       -e 's/^SLIB_INSTALL_NAME=.*/SLIB_INSTALL_NAME=$(SLIBNAME)/' -e 's/^SLIB_INSTALL_LINKS=.*/SLIB_INSTALL_LINKS=/' ffbuild/config.mak
make -j$(sysctl -n hw.ncpu); make install
mkdir -p $A/out/lib; for l in avcodec avformat avutil swscale swresample; do cp $A/ffprefix/lib/lib$l.so $A/out/lib/; done
echo done; ls -la $A/out/lib
