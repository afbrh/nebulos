# core-albw: A Link Between Worlds (3DS)

A launcher for a separate app, `org.albw.port` ("A Link Between Worlds"): the native port is 32-bit (armeabi-v7a), which Nebulos's 64-bit process
cannot load.

## The port
- Source: `../albw-src`, a clone of [wylew/albw-native-android](https://github.com/wylew/albw-native-android) (commit 5598aa9), itself a fork of
  [spacestate1/albw-native](https://github.com/spacestate1/albw-native) (decompiled code from 7akeem0/albw-decomp-ai, which has no license). Local branch
  `nebulos-local`, never pushed.
- Upstream needs the European game. The Nebulos changes build it from the **US** game (`.code` SHA-1 `e6ab7d66...`): `tools/us_region.py` (European
  code addresses -> US), the US language function (`native/game/us_func_00297AD8.c`), US region, Mac build fixes.
- Build: `../albw-src/nebulos/build.sh <your US .cci>` (NDK 30, SDL 3.4.20, Gradle 9.4.1) ->
  `android/app/build/outputs/apk/release/app-release.apk`. **The APK holds game code: personal use only, never publish it** (and leave `albw` out of a
  public Nebulos release).

## On the device
- `adb push <your US .cci> /sdcard/Android/data/org.albw.port/files/rom.3ds` (once; uninstalling the app removes it with the saves).
- Saves, states and settings: `Android/data/org.albw.port/files/` (`share/albw-port/save`).
- One screen at a time; right-stick click swaps to the bottom screen and back.
- 4:3: the top screen is drawn 400x300 instead of 400x240, showing more of the world above and below. The 2D layout (hearts, message boxes) stays
  at its original size in the middle, so it sits about a tenth in from the top and bottom edges. `four_by_three 0` in
  `files/config/albw-port/layout.cfg` returns to 5:3.
  Testing on a copy of the saves: `ALBW_DATA_DIR=<folder>` in `files/albw.env` (make the folders with `adb shell mkdir` first; remove the file after).
- L3+R3: the port's menu. L3+L: save a state; L3+R: load it (twice).
