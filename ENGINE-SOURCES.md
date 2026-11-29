# Engine source trees: how to recreate them

Nebulos builds against local, patched checkouts of every emulator engine, placed next to this repo (`../eden-src` and so on, see
`settings.gradle.kts`). They are NOT in this repo and must never be pushed to the upstream projects. This file records how each one
was rebuilt on 2026-11-08 after the original machine was lost, so it can be done again. Patch files live in each `core-*/patches`
folder (`patches-rebuilt` where an older, partial set already existed).

Build environment used: Android Gradle Plugin 9.2.1, Kotlin 2.4.0, Gradle 9.4.1, JDK 17, cmake 3.31.6 + ninja from the Android SDK.
NDKs: 27.3.13750724 (Dolphin, PrimeHack, Wind Waker HD LLVM), 28.0.13004108 (WatermelonDS), 29.0.14206865 (Dusklight, ARMSX2),
30.0.16248370 (Eden, and the app's `ndkVersion` so native libraries get stripped). `glslangValidator` must be on the PATH; Rust
(rustup, target aarch64-linux-android) is needed by Dusklight and others.

A build with only some engines present: `./gradlew -Pnebulos.cores=eden :app:assembleRelease` (settings.gradle.kts and
app/build.gradle.kts read the same property; `app/src/noWatermelon` supplies a stand-in Application base class when WatermelonDS is absent).

| Engine | Upstream and base | Patches | State |
|---|---|---|---|
| eden-src | Eden `master` ae60f8e7f (version string 4.1.0-dev) | `core-eden/patches` | Java-side hooks rebuilt from the Release 15 decompile, UDP-socket and NSO-bss fixes re-applied. Link's Awakening (01006BB00C6F0000) runs on dynarmic (per-title override `setNebulosForceDynarmic`, patch 0009: its camera alternates every frame on NCE; a 30 FPS cap toggle was tried and removed, it did not improve the stutter). Pokemon Brilliant Diamond (0100000011D90000) is presented at 60 FPS: the composer forces its swap interval of 2 to 1 (patch 0008), and Nebulos disables fast forward for it. The performance and hardware (SoC) stats overlays are never shown (patch 0010). The game screen is locked to landscape (patch 0011; Eden's screen-layout setting used to unlock the sensor flip). Patch 0012 adds `NebulosBridge.beforeLoad` and `NativeLibrary.dumpRomfsFile` (extract one RomFS file): Skyward Sword HD's pause backdrop is cropped 4:3 -> 16:9 by patching a copy of Layout/MenuPause.arc made from the player's own game on first launch (`EdenMods.prepareRomfs`). Not recreated: vibration stubs, `InputOverlay` no-overlay flag, EmuReady launch paths. The flavor dimension is named `edenVersion` (WatermelonDS has its own `version` dimension). |
| lichii-android-src | pavelgajdo/Lichii-Android `nx2` 57c1360 (Hokkaido 0.6.4; builds on zortos293/Lichii) | `core-lichii/patches` | Switch 2 (`.nup`, system `SWITCH2`). Same structure as Eden, so Eden's embedding was repeated with these differences: Java package relocated `org.yuzu.yuzu_emu` -> `com.noryan.lichii` (JNI symbols and class strings too), native library `liblichii-android.so`, every layout/menu/navigation resource prefixed `lichii_` (Eden only prefixed the colliding ones; Lichii's unprefixed names would clash with Eden's), flavor dimension `lichiiVersion` (mainline build; the app manifest `tools:overrideLibrary` lowers its minSdk 33), own data dir `<externalFilesDir>/lichii` (`NebulosBridge.dataRoot`; keys and firmware are copied from Eden's folder by `LichiiSetup.shareFromEden`), own driver install dir `lichii_gpu_driver`. Build needs NDK 30 (NDK 28's libc++ has no `std::atomic_ref`), CMake 3.31.6, `#include <vector>` in common/android/android_common.h and `return {};` in two functions of common/fs/fs_android.cpp. The SDL Java classes (org.libsdl.app, identical to Eden's) are stripped from Lichii's runtime jar so R8 sees one copy. Eden patches reused: 0001-0007 (embedding, build, prefixes, with `eden_` -> `lichii_`), 0010, 0011; NOT reused: Eden-only mods (0008, 0009, 0012). Defaults set by the core: Turnip driver, `oot_anti_aliasing`=No sharpening, memory layout 12 GiB, texture-cache thresholds 1024/1536 MiB. **Status 2026-11-14:** builds, registers, routes `.nup` and launches Ocarina of Time (0400486024DEC000) on the 12 GB Nova, but Android kills the game process for low memory ~4 min in; a 16 GB device is the expected target. Patch 0003 (2026-11-14): intro-video artifacts (blocks of the previous scene inside the new frame, seen on a cold shader cache) came from `WaitForRelease` in nx2_gsv.h giving the guest GPU only 100 ms to finish reading a decoder image before the next frame was written over it; now 2 s. Verified clean with the cache cleared. Not done: in-game menu works, but input verified, other NX2 titles, `.xci`/`.nsp` Switch 2 detection. |
| dolphin-src | dolphin-emu/dolphin d57e268691 (2026-10-10) | `core-dolphin/patches`, `patches-rebuilt` | Patches 0001-0006 applied; two earlier patches (shader compile progress hook, shake override) were never exported and are RECONSTRUCTED in `patches-rebuilt`. |
| primehack-romcore-src | shiiion/dolphin, branch `nebulos` | `core-primehack/patches` | Survived intact (only file modes were flipped; `git config core.fileMode false`). |
| dusklight-src | TwilitRealm/dusklight b245c6bef8, aurora 08122911e8, borealis 8a1c87eb89 | `core-dusklight/patches` | README recipe followed; dusklight 0003 skipped (already contained in 0002). |
| jak-android-src | open-goal/jak-project 4172dfe7 + local branch `android-port` (never pushed; origin is upstream) | the branch itself (`git log android-port`); `core-jak/native/build.sh` builds it | Android arm64 port (GLES 3.2 renderer, AAudio, NDK 27) + Nebulos embed layer (`game/nebulos_embed.cpp`). See `core-jak/README-jak.md`. |
| armsx2-src | ARMSX2 `rebase-2.9`, HEAD 22cae50af7 | `core-armsx2/patches` | Survived; 9,595 missing files restored from git; shaderc third_party dirs refilled from the revisions in shaderc's DEPS. The 16 KB-page library is not built. |
| azahar-src | azahar-emu/azahar 6b4e7f2e6 | `core-azahar/patches` | Hooks RECONSTRUCTED. Renderer half of 4:3 Fill REBUILT 2026-11-09 (patches 0003-0005: vertex shader scales the rotated top-screen axis by 0.8, 2D edge-anchored; the top screen is recognised by its 240x400 / 480x400 VIEWPORT (not the framebuffer width: ALBW shares one 240x400 framebuffer between both screens, MM3D uses 512x400); verified on OoT3D by comparing the title logo's aspect with the 5:3 view). NOT recovered: draw-blending half of the 60 FPS patch, `svcprof`, the perf_stats frame-limiter fix, RomRunner-era edits listed in `core-azahar/LICENSE-NOTES.md`. Portable save paths (`!`-prefixed absolute paths) are a guess.
  **4:3 Fill, game-side (2026-11-14):** the shader widening only shows MORE of what the game drew, and ALBW culls to the original view (blue holes in the extra strips). Patch 0006: present-shader fade of those strips (fallback for games without a camera patch) and a "game camera patched" mode (frame-patch flag address 1) in which the vertex shader leaves 3D draws alone. `AzaharFovPatch.kt` patches ALBW (USA 0004000000 0EC300) itself: the projection builder at 0x57F6C0 gets a cave in the unused end of the code segment (0x69211C) that multiplies 1/(t-b) by 0.8. Verified on the Nova; RE notes live outside the repo (nebulos-albw-re). |
| watermelonds-src | SapphireRhodonite/WatermelonDS tag 0.8.0.rc2 (6f716d78), NOT rafaelvcaetano's repo | `core-watermelonds/patches` | Nebulos seam, DSi/DSiWare changes RECONSTRUCTED; JNI symbols match (129/129). Stand-in `m3_split_button_chevron_avd` icon because Nebulos pins Material 1.12.0. Guessed: `notice()` long duration, `nebulosClose()`. The DS emulator is pinned to landscape (patch 0005): the engine's `setLayoutOrientation` otherwise unlocked rotation for "follow system"/portrait layouts. |
| retroarch-src | libretro/RetroArch 4c61f9fede (2026-09-29, inferred from the old binary) | `core-retroarch/patches`, `patches-rebuilt` | `nebulos_bridge.c` ops 0-6 RECONSTRUCTED from the old binary's disassembly (op 2 omits an OSD message after a state load). JNI symbols match (14/14). |
| wwhd-src | Nycolazs/WindWakerHD-Android-Plus tag v1.11.1 | `core-wwhd/patches` | One CMake fix for Mac hosts. LLVM 20.1.8 built at `../wwhd-llvm/install`. JNI symbols match (48/48). |

## Things that only showed up when the engines ran together on the device (2026-11-08)

- Several libraries define resources with the same names (layouts, navigation graphs, menus). The merged app keeps one of each, so Eden's
  18 colliding layouts, 2 navigation graphs and 4 menus are prefixed `eden_` in eden-src (as the old build did). If a new engine
  is added, check `res/layout`, `res/navigation`, `res/menu` for name clashes first.
- Eden's library must NOT run R8 on itself (`isMinifyEnabled = false`): its own rules stripped `NebulosBridge` and reshaped `Game`'s
  constructors. The app's R8 does the shrinking, with the keep rules in `app/proguard-rules.pro`.
- Do not use Kotlin default arguments when calling an engine class from a Nebulos core (`EdenCore` calls `Game`'s full constructor).
- Azahar save states are tied to the Azahar build that made them ("Savestate version mismatch" on load): a rebuilt Azahar cannot load
  states made by the old one. In-game saves are unaffected.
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

Game files: the first launch dumps the user's own game through Eden (EdenDumpService, `:eden` process; needs the Eden update 1.4.3 installed) into
`<app external files>/native-dumps/0100F2C0115B6000` on the INTERNAL volume (about 17 GB, ~5 minutes; on an SD card the 300,000 small files take hours).
The GPU driver is Eden's bundled Turnip R8 (the only build tested with VK_KHR_map_memory2, which the placed-heap path needs). Saves are the
game's own, in the app's internal files (`files/totk`), not in `_Nebulos`.

## BOTWRecompAndroid (core-botw), rebuilt 2026-11-19

`../botwrecomp-src` = https://github.com/mamcjr/BOTWRecompAndroid at 43c199a (v0.4.6-beta), branch `nebulos-local` (local commits, never pushed; the series is in
`core-botw/patches`, apply with `git am` on 43c199a). Local changes: Aspect "Fill (crop)" (4:3 world crop with the HUD moved inside; now the default),
`gpu_heap` and `shader_int32` on by default, the SDL3 Java package renamed (com.noryan.recompsdl, recomp-common), libbotw_main.so, no Zepp watch server,
macOS build fixes. Same prerequisites and layout as core-totk (FFmpeg is shared from `../totkdroid-src/android/deps/ffmpeg`; the static SDL3 is
`../botwrecomp-src/android/deps/out-static`). Game version supported: 1.6.0 (Eden's installed update; 1.8.2/1.9.0 would unlock 40/60 fps and the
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

Its own app (org.albw.port), built from `../albw-src`: wylew/albw-native-android 5598aa9 (fork of spacestate1/albw-native, MIT for the port's own code;
the decompiled sources from albw-decomp-ai have no license), local branch `nebulos-local` (never pushed), adapted to the US game. Holds game code: never
publish it. See `core-albw/README-albw.md`.

## Samus Returns native port (core-msr), added 2026-11-27

Its own app (io.github.gminustwo.msrnative), built from `../msr-src`: gminustwo/msr2ds 2.3.0 (commit 7efa466, GPL-2.0), local branch `nebulos-local`
(never pushed). The app holds no game code; the library recompiled from the user's own US dump is copied to the device. See `core-msr/README-msr.md`.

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
