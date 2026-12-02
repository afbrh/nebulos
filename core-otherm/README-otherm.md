# core-otherm: Metroid: Other M (Wii), native port

A static recompilation of the game (gminustwo/otherm-recomp, GPL-3.0) as a Nebulos core. **The app holds no game code.** On the first launch the
device translates the player's own disc into C++, compiles it and links it with the port's engine (`OthermBuild`).

## What the app ships (all made on the Mac from `../otherm-src`, local branch `nebulos-local`, never pushed)
- `libotm_translator.so`: the project's C# translator compiled for Android (.NET 8 NativeAOT).
- `libotm_llvm.so`: Clang + LLD 20.1.8 in one program, AArch64 only.
- `libotm_disc.so` + `libnod.so`: unpacks the disc image.
- assets `otherm_kit.zip` (one archive: the Android packager drops assets in folders starting with `_`): `engine.o` (runtime, Aurora, Dawn, SDL ... as one relocatable object), the headers the translated code includes, NDK link
  libraries, the translator's project files and the compiler/linker arguments. assets `otherm_runtime`: the engine's data files.

## Building (on the Mac, before Gradle)
1. Once: .NET 8 SDK in `toolchain/dotnet`, pinned sources in `dependencies/`, nod in `toolchain/android`, the NDK, and the first Android build's
   fetched Dawn / mbed TLS (`build-nebulos/_deps`).
2. Once: LLVM's `llvm-project-20.1.8.src.tar.xz` (SHA-256 `6898f963...333d`) unpacked in `../llvm-ondevice/src`, and in
   `../llvm-ondevice/nuget-download` the .NET 8.0.34 packages `microsoft.dotnet.ilcompiler`, `runtime.osx-arm64.microsoft.dotnet.ilcompiler`,
   `runtime.linux-arm64.microsoft.dotnet.ilcompiler`, `microsoft.netcore.app.runtime.nativeaot.linux-bionic-arm64`,
   `microsoft.net.illink.tasks`, plus `yamldotnet` 15.1.2.
3. `bash tools/ondevice/build-llvm.sh`, `bash tools/ondevice/build-translator.sh`, `bash tools/ondevice/configure-engine.sh`.
4. A translation of the disc in `generated/` (only read, to list the headers the translated code includes).
5. `python3 -I tools/ondevice/make_kit.py` after any engine, translator or project change. It writes `nebulos/ondevice/`, which this module packs.
`tools/ondevice/*-on-device.sh` run the same steps over adb for testing.

## On the device
- First launch: unpacks the disc image (about 7 GB) to `Nebulos-gamedata/R3OE01/DATA` on the image's volume, then builds the game
  (`<files>/otherm/build`, about 1 GB while building) into `<files>/otherm/game/libotherm_main.so`. An update that changes the kit rebuilds it.
  A build cut short is meant to continue where it stopped (not tested yet).
- Measured on the Nova (2026-11-28): unpacking the disc about 24 minutes, building about 10.5 minutes.
- Data (settings, logs, controller profile): `<external files>/otherm`. Saves and save states: `_Nebulos/otherm-core`.
- `<external files>/runtime-env-otherm.txt`: KEY=VALUE lines become the game's environment (debugging).

## Screen and controls
- 4:3 view (Config.toml `[video] aspect_mode = 2` on a 4:3 screen): the 3D camera is 4:3 with a slightly taller view, the HUD sits at the top
  of the screen, menus and movies keep their shape in the middle.
- The controls follow the port's Wii Remote profile (`Metroid.ini`): left stick / d-pad move, bottom button jump (Wii 2), left button fire (Wii 1), right button
  the Wii Remote's B, top button its A, R2 aim (first person), L2 tilt, Select + Start the port's own Options. Back opens the Nebulos menu.
- Shaders: "skip" (a draw is left out while its shader compiles); the generic ubershader crashes the Nova's driver.

## Known limits and traps
- Seen once (2026-11-28), cause unknown: on a first launch the game stayed on its green background after writing `system.bin` (that copy to the SD
  card took 2 s; usually 0.2 s) and never made the other save files. Closing and starting it again worked; four later clean starts did too.
- Leaving the app must pause the game (`OthermSession.background`): left running while its surface was gone, the game's scheduler idled for good.
- The graphics driver's memory grows with every shader built in a session; building all ~14,600 at once ran out at about 4 GB. A very long session
  may do the same (not seen). `Pipelines built:` lines in the log show the growth.
- The translator also runs on Android, so it must stay free of reflection-based serialisers and of the platform's cryptography (OpenSSL).
- The engine is GPL-3.0: sharing the app means offering the modified source of `../otherm-src` too.
