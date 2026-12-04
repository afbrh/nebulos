#!/bin/bash
# Builds "Accreator.app" next to this script. The app runs the Python scripts in ../ (the path is written into the app).
set -euo pipefail
cd "$(dirname "$0")"
swift build -c release
APP="Accreator.app"
rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
cp .build/release/Accreator "$APP/Contents/MacOS/Accreator"
(cd .. && pwd) > "$APP/Contents/Resources/builder_dir.txt"
cp AppIcon.icns "$APP/Contents/Resources/AppIcon.icns"
cp ../../app/src/main/res/font/hylian_pixel.ttf "$APP/Contents/Resources/hylian_pixel.ttf"   # the same pixel font the Nebulos app uses
# The small box art for the Box Art view (boxart/<game file name>.jpg) rides inside this program too
if [ -d boxart ]; then cp -R boxart "$APP/Contents/Resources/boxart"; echo "bundled the box art ($(ls boxart | wc -l | tr -d " ") images)"; else echo "no boxart folder: the Box Art view shows game names on its tiles"; fi
# The Nebulos app file rides inside this program, so the one button can install it (cloned, not copied, on APFS)
APK=../../app/build/outputs/apk/release/app-release.apk
if [ -f "$APK" ]; then cp -c "$APK" "$APP/Contents/Resources/Nebulos.apk" 2>/dev/null || cp "$APK" "$APP/Contents/Resources/Nebulos.apk"; echo "bundled the app file ($(du -h "$APP/Contents/Resources/Nebulos.apk" | cut -f1))"; else echo "no app file found at $APK: the program will ask for one"; fi
cat > "$APP/Contents/Info.plist" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleExecutable</key><string>Accreator</string>
    <key>CFBundleIdentifier</key><string>com.noryan.nebulos.builder</string>
    <key>CFBundleIconFile</key><string>AppIcon</string>
    <key>CFBundleName</key><string>Accreator</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>0.1</string>
    <key>CFBundleVersion</key><string>1</string>
    <key>LSMinimumSystemVersion</key><string>13.0</string>
    <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
EOF
codesign --force --sign - "$APP" >/dev/null 2>&1 || true
echo "built: $(pwd)/$APP"
