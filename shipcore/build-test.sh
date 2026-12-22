#!/bin/bash
# Builds the Ship of Harkinian iOS test app (simulator) from ../../shipwright-src/build-ios.
set -e
cd "$(dirname "$0")"
SRC=../../shipwright-src/build-ios
OUT=build/test
rm -rf $OUT/Ship.app; mkdir -p $OUT/Ship.app
LIBS=$(find $SRC -name "*.a" ! -name "libSDL2main.a" | tr '\n' ' ')
SDK=$(xcrun --sdk iphonesimulator --show-sdk-path)
xcrun --sdk iphonesimulator clang++ -arch arm64 -mios-simulator-version-min=16.0 -isysroot $SDK -fobjc-arc -O1 \
  test/main.m -Wl,-force_load,$SRC/soh/libsoh.a -o $OUT/Ship.app/Ship $LIBS \
  -framework UIKit -framework Foundation -framework Metal -framework QuartzCore -framework CoreAudio -framework AudioToolbox \
  -framework AVFoundation -framework GameController -framework CoreHaptics -framework CoreMotion -framework CoreGraphics \
  -framework CoreFoundation -framework CoreVideo -framework ImageIO -framework MobileCoreServices -framework Security \
  -framework UniformTypeIdentifiers -framework CoreBluetooth -framework OpenGLES -lz -lbz2 -lc++ -liconv
cat > $OUT/Ship.app/Info.plist <<P
<?xml version="1.0" encoding="UTF-8"?><!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleIdentifier</key><string>com.noryan.shiptest</string><key>CFBundleExecutable</key><string>Ship</string>
<key>CFBundleName</key><string>Ship</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleVersion</key><string>1</string>
<key>CFBundleShortVersionString</key><string>1</string><key>MinimumOSVersion</key><string>16.0</string>
<key>UIRequiredDeviceCapabilities</key><array><string>arm64</string></array><key>UILaunchScreen</key><dict/><key>UIApplicationSceneManifest</key><dict><key>UIApplicationSupportsMultipleScenes</key><false/><key>UISceneConfigurations</key><dict><key>UIWindowSceneSessionRoleApplication</key><array><dict><key>UISceneConfigurationName</key><string>Default</string><key>UISceneDelegateClassName</key><string>SceneDelegate</string></dict></array></dict></dict>
<key>UISupportedInterfaceOrientations</key><array><string>UIInterfaceOrientationLandscapeLeft</string><string>UIInterfaceOrientationLandscapeRight</string></array>
</dict></plist>
P
echo built $OUT/Ship.app
