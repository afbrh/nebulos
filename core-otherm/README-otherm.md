# core-otherm: Metroid: Other M (Wii), native port

A static recompilation of the game (gminustwo/otherm-recomp, GPL-3.0) as a Nebulos core. **The APK holds the game's recompiled code: personal use
only, never in a public release.**

## Building
The game library is built outside Gradle, from `../otherm-src` (local branch `nebulos-local`, never pushed):

1. Once: .NET 8 SDK in `toolchain/dotnet`, the pinned sources in `dependencies/`, nod built in `toolchain/android` (see the project's
   `tools/*.ps1`; the Mac equivalents used here are `tools/build-android-mac.sh` and `tools/build-nebulos.sh`).
2. Once: the disc extracted to `Disc/DATA` (dolphin-tool), `project/tools/prelink_otherm_rel.py` and `gen_function_map.py` (see
   `tools/setup-otherm.ps1`), then the translator (`translate-recursive`, `generate-data-init`, `emit-build-shards`; `tools/build-otherm.ps1`).
3. `bash tools/build-nebulos.sh` stages `nebulos/jniLibs` and `nebulos/assets`, which this module packs.

## On the device
- First launch unpacks the disc image (about 7 GB, several minutes) to `Nebulos-gamedata/R3OE01/DATA` on the image's volume.
- Data (settings, logs, controller profile): `<external files>/otherm`. Saves and save states: `_Nebulos/otherm-core`.
- `<external files>/runtime-env-otherm.txt`: KEY=VALUE lines become the game's environment (debugging).

## Screen and controls
- 4:3 view (Config.toml `[video] aspect_mode = 2` on a 4:3 screen): the 3D camera is 4:3 with a slightly taller view, the HUD sits at the top
  of the screen, menus and movies keep their shape in the middle.
- The controls follow the port's Wii Remote profile (`Metroid.ini`): left stick / d-pad move, bottom button jump (Wii 2), left button fire (Wii 1), right button
  the Wii Remote's B, top button its A, R2 aim (first person), L2 tilt, Select + Start the port's own Options. Back opens the Nebulos menu.
- Shaders: "skip" (a draw is left out while its shader compiles); the generic ubershader crashes the Nova's driver.

## Known limits and traps
- Leaving the app must pause the game (`OthermSession.background`): left running while its surface was gone, the game's scheduler idled for good.
- The graphics driver's memory grows with every shader built in a session; building all ~14,600 at once ran out at about 4 GB. A very long session
  may do the same (not seen). `Pipelines built:` lines in the log show the growth.
- The first unpacking on the Nova's SD card took about 24 minutes.
