# Engine source trees: how to recreate them

Nebulos builds against local, patched checkouts of every emulator engine, placed next to this repo (`../jak-android-src` and so on, see
`settings.gradle.kts`). They are NOT in this repo and must never be pushed to the upstream projects. This file records how each one
was rebuilt on 2026-11-08 after the original machine was lost, so it can be done again. Patch files live in each `core-*/patches`
folder (`patches-rebuilt` where an older, partial set already existed).

Build environment used: Android Gradle Plugin 9.2.1, Kotlin 2.4.0, Gradle 9.4.1, JDK 17, cmake 3.31.6 + ninja from the Android SDK.
NDKs: 27.3.13750724 (PrimeHack, Wind Waker HD LLVM), 29.0.14206865,
30.0.16248370 (the app's `ndkVersion` so native libraries get stripped). `glslangValidator` must be on the PATH; Rust
(rustup, target aarch64-linux-android) is needed by several engines.

A build with only some engines present: `./gradlew -Pnebulos.cores=primehack :app:assembleRelease` (settings.gradle.kts and
app/build.gradle.kts read the same property; `app/src/noWatermelon` supplies a stand-in Application base class when WatermelonDS is absent).

| Engine | Upstream and base | Patches | State |
|---|---|---|---|
| primehack-romcore-src | shiiion/dolphin, branch `nebulos` | `core-primehack/patches` | Survived intact (only file modes were flipped; `git config core.fileMode false`). |
| jak-android-src | open-goal/jak-project 4172dfe7 + local branch `android-port` (never pushed; origin is upstream) | the branch itself (`git log android-port`); `core-jak/native/build.sh` builds it | Android arm64 port (GLES 3.2 renderer, AAudio, NDK 27) + Nebulos embed layer (`game/nebulos_embed.cpp`). See `core-jak/README-jak.md`. |
| wwhd-src | Nycolazs/WindWakerHD-Android-Plus tag v1.11.1 | `core-wwhd/patches` | One CMake fix for Mac hosts. LLVM 20.1.8 built at `../wwhd-llvm/install`. JNI symbols match (48/48). |

> **Scope cut 2026-12-01.** The app now covers 30 games. These cores were removed from the app (code in git tag
> `pre-scope-cut-2026-12-01` and `~/Desktop/claude/_backup_removed_cores_2026-12-01/`; their rows below still describe the sources, which
> stay beside this repo): sm3dw, galaxy, smg2, sunshine, otherm, shipwright (Ocarina of Time N64), oracles, ph, st, darkcloud, primehack,
> zelda2, nsmbu. Restoring: see the backup folder's README-restore.md.

## Things that only showed up when the engines ran together on the device (2026-11-08)

- The Eden, ARMSX2, Dolphin, RetroArch, Lichii, Azahar and WatermelonDS cores were removed on 2026-11-29. Notes below that compare with Eden describe where code came from.
- Several libraries define resources with the same names (layouts, navigation graphs, menus). The merged app keeps one of each, so Eden's
  18 colliding layouts, 2 navigation graphs and 4 menus are prefixed `eden_` in eden-src (as the old build did). If a new engine
  is added, check `res/layout`, `res/navigation`, `res/menu` for name clashes first.
- An embedded engine's library should not run R8 on itself; the app's R8 does the shrinking, with the keep rules in `app/proguard-rules.pro`.
- Do not use Kotlin default arguments when calling an engine class from a Nebulos core.
- On-device test harness: scripts in the session scratchpad drove the Nova with controller key events (R1 switches tab, D-pad down +
  A opens the launch panel). The Nova must be kept awake (`adb shell svc power stayon true`).

Retired 2026-11-10 and RESTORED 2026-11-21: Ship of Harkinian (`:core-shipwright`, Ocarina of Time; source `../shipwright-src`, host deps `../shipwright-hostdeps`; core-shipwright/README-shipwright.md) and 2 Ship 2 Harkinian (`:core-twoship`, Majora's Mask; source `../twoship-src`; core-twoship/README-twoship.md).

Not an engine: PPSSPP (`ppsspp-src`) has no Nebulos core module; it was not rebuilt.

Nothing here has been run on a device since the rebuild: test every engine on hardware before releasing.
| celosia-src | HenryKun55/celosia (GPL-3.0) + local branch `nebulos-android` (never pushed; origin is upstream) | the branch itself (`git log nebulos-android`); `core-sotc/native/build.sh` builds it | Android arm64 port of the Shadow of the Colossus (PS2 USA) static recompilation: GLES 3.2 renderer via its own EGL context, host pause, Nebulos embed layer (`ps2_android_nebulos.cpp`). See `core-sotc/README-sotc.md`. |
| astral-src | classicrob/Astral-Italian 7fdb1c38 (CC0 project code) + local branch `nebulos-android` (never pushed); Aurora 08122911 in `../smg2-research/aurora-pristine` | the branch itself; build scripts in `astral-src/nebulos/` | Super Mario Galaxy 2, `core-smg2`. Borrows Dawn, SDL, SQLite and libadrenotools from the Prime port trees. |

## TOTKDroid (core-totk), rebuilt 2026-11-19

`../totkdroid-src` = https://github.com/mamcjr/TOTKDroid at 6eb5bac, branch `nebulos-local` (local commits, never pushed; the series is in
`core-totk/patches`, apply with `git am` on 6eb5bac). Local changes: Aspect "Fill (crop)" (4:3 world crop with the HUD moved inside; the
default) and "Taller view"; `gpu_heap` and `shader_int32` on by default; the SDL3 Java package renamed (com.noryan.recompsdl, recomp-common)
and the library named libtotk_main.so; macOS build fixes. The face-button swap (patch 0003) is reverted by 0008: Nebulos's virtual pad assumes
the Nintendo layout by position.

Prerequisites (macOS host): `android/deps/build_deps.sh` (SDL3, shaderc, headers), `android/deps/build_ffmpeg_mac.sh` (FFmpeg 9.0.2 with the Opus
decoder), then `recomp-common/build_sdl_static.sh` with `BOTW_SRC=<checkout with android/deps/work/sdl>`, copying its `android/deps/out-static`
into totkdroid-src. JDK 17, NDK 30.0.16248370, cmake 3.31.6.

Game files: the first launch extracts the user's own XCI (base + the 1.4.3 update inside it) with `SwitchXciDump` (hactool) into
`<app external files>/native-dumps/0100F2C0115B6000` on the INTERNAL volume (about 17 GB; on an SD card the 300,000 small files take hours).
The GPU driver is the bundled Turnip R8 (`recomp-common` assets; (the only build tested with VK_KHR_map_memory2, which the placed-heap path needs). Saves are the
game's own, in the app's internal files (`files/totk`), not in `_Nebulos`.

## BOTWRecompAndroid (core-botw), rebuilt 2026-11-19

`../botwrecomp-src` = https://github.com/mamcjr/BOTWRecompAndroid at 43c199a (v0.4.6-beta), branch `nebulos-local` (local commits, never pushed; the series is in
`core-botw/patches`, apply with `git am` on 43c199a). Local changes: Aspect "Fill (crop)" (4:3 world crop with the HUD moved inside; now the default),
`gpu_heap` and `shader_int32` on by default, the SDL3 Java package renamed (com.noryan.recompsdl, recomp-common), libbotw_main.so, no Zepp watch server,
macOS build fixes. Same prerequisites and layout as core-totk (FFmpeg is shared from `../totkdroid-src/android/deps/ffmpeg`; the static SDL3 is
`../botwrecomp-src/android/deps/out-static`). Game version supported: 1.6.0 (the update inside the XCI; 1.8.2/1.9.0 would unlock 40/60 fps and the
true 4:3 camera but are not available). Game files, driver and saves work as for core-totk (dump on the internal volume, ~15 GB, ~4 minutes).

## zelda3 (core-zelda3), added 2026-11-26

`../zelda3-src`: snesrev/zelda3 (MIT) commit 45a149d, local branch `nebulos-local` (never pushed; origin is upstream). SDL2 2.32.10 is copied from
`../sm64-sdl2-orig` and renamed by `zelda3-src/nebulos/rename_sdl.sh`. Built by Gradle from `core-zelda3/src/main/cpp`. See `core-zelda3/README-zelda3.md`.

## sm (core-supermetroid), added 2026-11-26

`../sm-snes-src`: Super Metroid decompilation, local branch `nebulos-local` on nickdesaulniers/sm c4b8c21 (itself on snesrev/sm 578f90b); push
disabled. SDL2 2.32.10 renamed by `sm-snes-src/nebulos/rename_sdl.sh`. Built by Gradle from `core-supermetroid/src/main/cpp`. See
`core-supermetroid/README-supermetroid.md`.

## smw (core-smw), added 2026-11-26

`../smw-src`: snesrev/smw commit eae20c6, local branch `nebulos-local` (push disabled). SDL2 2.32.10 renamed by `smw-src/nebulos/rename_sdl.sh`.
Built by Gradle from `core-smw/src/main/cpp`. See `core-smw/README-smw.md`.

## LegendOfZeldaNESRecomp (core-zelda1), added 2026-11-27

`../zelda1-src`: mstan/LegendOfZeldaNESRecomp (PolyForm Noncommercial) commit e74111f with its nesrecomp and recomp-ui submodules, local branch
`nebulos-local` (never pushed). SDL2 2.32.10 is copied from `../sm64-sdl2-orig` and renamed by `zelda1-src/nebulos/rename_sdl.sh`. The code is generated
from the user's own ROM: the library is never part of a public release. See `core-zelda1/README-zelda1.md`.

## SuperMarioBrosNESRecomp (core-smb1), added 2026-11-27

`../smb1-src`: mstan/SuperMarioBrosNESRecomp (PolyForm Noncommercial) commit de4218f with its submodules, local branch `nebulos-local` (never pushed).
SDL2 2.32.10 renamed by `smb1-src/nebulos/rename_sdl.sh`. The code is generated from the user's own ROM: the library is never part of a public release.
See `core-smb1/README-smb1.md`.

## A Link Between Worlds native port (core-albw), added 2026-11-27

Run inside Nebulos since 2026-11-29 as a 32-bit program, built from `../albw-src`: wylew/albw-native-android 5598aa9 (fork of spacestate1/albw-native, MIT for the port's own code;
the decompiled sources from albw-decomp-ai have no license), local branch `nebulos-local` (never pushed), adapted to the US game. Holds game code: never
publish it. See `core-albw/README-albw.md`.

## Samus Returns native port (core-msr), added 2026-11-27

Built into Nebulos since 2026-11-29 from `../msr-src`: gminustwo/msr2ds 2.3.0 (commit 7efa466; `native/` GPL-3.0-or-later, `src/` and `tools/`
GPL-2.0-or-later), local branch `nebulos-local` (never pushed). The app holds no game code; the library recompiled from the user's own US dump is
copied to the device. The Java files adapted from it are covered by `core-msr/NOTICE`. See `core-msr/README-msr.md`.

## Metroid: Zero Mission and Fusion native ports (core-mzm, core-mfusion), added 2026-11-27

`../mzm-src`: kalasyan/metroid-zm-recomp b33c9df; `../mf-src`: kalasyan/metroid-fs-recomp 62c52f4 (decompilations metroidret/mzm and metroidret/mf, MIT;
port layers GPL-3.0). Local branches `nebulos-local`, never pushed. Libraries hold decompiled game code: leave them out of public releases. See
`core-mzm/README-mzm.md` and `core-mfusion/README-mfusion.md`.

## New Super Mario Bros. U Deluxe 32-bit port (core-nsmbu), added 2026-11-28

`../nsmbud-research/trial32`: this project's own host for the game's AArch32 code, with an edited copy (rt/) of the shared Switch runtime from
`../smorecomp-src` built for armv7. Local git, never pushed. No game code in the app. See `core-nsmbu/README-nsmbu.md`.

## Metroid: Other M native port (core-otherm), added 2026-11-28

`../otherm-src`: github.com/gminustwo/otherm-recomp at 7f0bbd2 (GPL-3.0; built on WiiCompiled and Aurora, both credited there), local branch
`nebulos-local`, push disabled. Changes there: a 4:3 view, a cap on shaders built ahead, Nebulos pause / save state / save folder hooks, Mac build
scripts, and the on-device build (`tools/ondevice/`: the translator runs on Android, the engine is built without translated code). SDL3 is
recomp-common's renamed 3.4.16. The app holds NO game code: the device builds the game from the player's disc with Clang + LLD (llvm-project
20.1.8, Apache-2.0 with LLVM exception) and the translator (.NET 8 NativeAOT, MIT runtime). See `core-otherm/README-otherm.md`.

## phantom-hourglass-recomp (core-ph), added 2026-11-29

`../ph-src` = https://github.com/dguillot-gh/phantom-hourglass-recomp at f5be10a (GPL-3.0), branch `nebulos-local` (local commits, never pushed; push URL
disabled), submodule `third_party/melonDS` at 906e9eb. Local changes are in `core-ph/patches` (apply with `git am` on f5be10a). SDL3 is Nebulos' static
build (recomp-common), NDK 28.2.13676358, CMake 3.31.6. No game code is built: the app builds the game on the device from the player's ROM.

## PrimeRecomp (core-mpr), added 2026-11-29

`../primerecomp-src` = https://github.com/gminustwo/primerecomp at d86293a, v0.1.4 (MIT; a fork of LAS Recomp), branch `nebulos-local` (local commits,
never pushed; push URL disabled). Local changes are in `core-mpr/patches` (apply with `git am` on d86293a). Its runtime is the `mpr_main` target of
`core-smo/src/main/cpp/CMakeLists.txt` (SDL3, FFmpeg, shaderc, libadrenotools and volk are the Switch cores'). No game code is built or bundled: the
game's own ARM64 code runs from the user's files. See `core-mpr/README-mpr.md`.

## spirit-tracks-recomp (core-st), added 2026-11-29

`../st-src` = https://github.com/dguillot-gh/spirit-tracks-recomp at 6cc87d9 (GPL-3.0), branch `nebulos-local` (local commits, never pushed; push URL
disabled), submodule `third_party/melonDS` at 906e9eb. Local changes are in `core-st/patches` (apply with `git am` on 6cc87d9). SDL3 is Nebulos' static
build (recomp-common), NDK 28.2.13676358, CMake 3.31.6. No game code is built: the app builds the game on the device from the player's ROM.

## oracles-decomp (core-oracles), added 2026-11-29

`../oracles-src` = https://github.com/kirby-letsgo/oracles-decomp at 3744aaf (GPL-3.0), branch `nebulos-local` (local commits, never pushed; push URL
disabled); its `ref/oracles-disasm` submodule is not needed. Local changes are in `core-oracles/patches` (apply with `git am` on 3744aaf). The app is
built WITHOUT the game code: the device translates the user's ROM and compiles it with TinyCC (`../ph-src/third_party/tinycc`). SDL3 is
Nebulos' static build (recomp-common), NDK 28.2.13676358, CMake 3.31.6.

## Echoes native port (core-echoes), restored 2026-11-30

`../prime-research/echoes-core-src`: a work copy of a backup of the Metroid Prime 2 Echoes port (the author's repository is gone), with our edits in
`../prime-research/echoes-core-nebulos.patch`; native libraries built by its `build_native.sh` (NDK 29.0.14206865). It holds game code: personal use only,
never publish or push it, and leave `echoes` out of public releases (`-Pnebulos.cores=...` without it).

## metroprime3staticrecomp (core-corruption), added 2026-11-30

`../mp3-src/recomp` = https://github.com/bonllavier/metroprime3staticrecomp at 2a57280 (v0.1.8, GPL-3.0), local branch `nebulos-local`, push disabled; nod at
6a54b418 in `recomp/.tools/tools/nod-source`; helper scripts in `../mp3-research`. The built library holds translated game code: personal use only,
never publish, leave `corruption` out of public releases.

## twilight-princess-hd-recomp (core-tphd), added 2026-11-30

`../tphd-src` = https://github.com/AsadSi/twilight-princess-hd-recomp at 1f208ec (MPL-2.0), local branch `nebulos-local`, push disabled; helper scripts and
libraries in `../tphd-research`. The built library holds translated game code: personal use only, never publish, leave `tphd` out of public releases.

## Longshot (core-longshot), added 2026-11-30

`../longshot-src` = https://git.magicbean.dev/MagicBeanDev/Longshot at 67efc4d (GPL-3.0) plus the Mac port, local branch `android`, never pushed; Android
build scripts, SDL copy, driver loader and the patched Turnip in `../longshot-android`. The built libraries hold translated game code: personal use only,
never publish, leave `longshot` out of public releases.
