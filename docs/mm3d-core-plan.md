# core-mm3d plan (Majora ReMasked as the 3DS engine, replacing core-azahar)

Decision (2026-12-08): the Majora ReMasked fork (mm3d-src, branch nebulos-work, a82c244) replaces Azahar as the 3DS engine.
Same Java package (org.citra.citra_emu) and lib (libcitra-android.so), so core-azahar's composite build can point at it.

## Findings from a trial port (reverted, nothing kept)
- core-azahar patches 0001/0002 do NOT apply: 11 rejected hunks (build.gradle.kts x2, CitraApplication, EmulationActivity,
  EmulationFragment, SettingsFile, Int/BooleanSetting, GpuDriverHelper, native.cpp, file_util.h). GamepadEventHandler.kt is gone in the fork.
  The fork's settings API is newer, so the compat shims must be rewritten by hand.
- The fork app is not a plain Azahar app. Library conversion must keep or replace:
  * Qt Android (Core/Gui) + ImGui overlay, built with -PdekuiQtRoot/-PdekuiQtHost; Qt's Java side must live in the library.
  * Chaquopy (Python) for model/voice conversion at setup (DekuiModelConverter, DekuiVoiceConverter).
  * The first-run game setup flow (DekuiGameSetup, DekuiAndroidSetup, project-restoration assets, supported-rom.json): it rebuilds
    game files from the user's ROM. Nebulos needs its own entry for this, and a "no game code in the app" check.
  * Assets staged from mm3d-src/resources/mm3d (defaults, setup files).
- core-azahar's Kotlin glue (AzaharHost, AzaharSession, AzaharFourThree, AzaharSixtyFps, AzaharPatches) assumes Azahar JNI calls
  (setFourThreeFill, setFramePatch, setSaveDirectories, isEmulationFinished). The fork has native 4:3 and 60 fps, so FourThree/SixtyFps/
  Patches/screen-layout glue should be deleted, not ported. OoT3D then runs on the fork unpatched (untested).

## Steps
1. Library conversion of mm3d-src/src/android/app (AGP 9.2.1, no applicationId, keep Qt + Chaquopy), hand-port patch 0001 onto the fork.
2. Native: file_util save-directory overrides, JNI setSaveDirectories + isEmulationFinished (keep), drop the Azahar-only fill/frame patches.
3. core-azahar glue: slim down; settings: bake in 4x resolution, 4:3, A/B+X/Y flip, HUD defaults (already defaults in a82c244).
4. Setup flow: expose DekuiGameSetup through a Nebulos "prepare game" screen, data folder under the core's own folder (one folder per game).
5. Build, install on the Nova, test boot, 60 fps, saves, controller, sound. Then rename the core id to mm3d if wanted.

## Progress 2026-12-08
- Step 1 DONE: mm3d-src branch `nebulos-core` (commit 43d3da4) builds :app as an Android library. AGP 9.2.1 + Kotlin 2.4.0 + Gradle 9.4.1,
  Chaquopy 17.1.0 and Qt both still work. `./gradlew :app:assembleVanillaPerformance -PdekuiPresentation=true -PdekuiQtRoot=... -PdekuiQtHost=...`
  gives app/build/outputs/aar/app-vanilla-performance.aar (native lib + Qt + Python included). Fixes needed: Provider-based sourceSets -> .get().asFile,
  BuildConfig VERSION_NAME/VERSION_CODE added by hand, generateLocaleConfig removed, applicationId/signing/ktlint/validation-layer download removed.
- Step 3 finding: core-azahar's glue (AzaharHost etc.) is Azahar-specific (custom screen layouts, 4:3 fill, 60 fps patches, FOV patch). Write a slim
  new glue instead of porting it. The fork keeps its own storage (/sdcard/mm3dport via DekuiStorage) and setup flow; those need a decision
  (scoped storage inside Nebulos vs all-files access) before the hooks are ported.

## Progress 2026-12-08 (later)
- core-mm3d exists (core-mm3d/, settings.gradle.kts includeBuild ../mm3d-src/src/android, azahar parked). Full build + install verified on the Nova:
  Nebulos list -> Majora's Mask 3D tile -> Start opens the fork's launcher inside process :mm3d, "Start game" boots to the Clock Tower in 4:3.
- Needed fix in the fork: DekuiStorage.activate() must set shared-v1 BEFORE DirectoryInitialization.start() (hasWriteAccess reads root()).
- Not done: shared Nebulos menu/input mapper, ROM path passthrough, saves into the Nebulos save root, 3DS games other than MM3D, frame-rate check.

## Progress 2026-12-08 (open items closed)
- Shared Nebulos menu + input wired (Mm3dHost/Mm3dSession): Back opens the menu, save/load state, fast forward, controller mapping; extra row
  "ReMasked Settings" opens the fork's own settings (HUD, camera, graphics) and Resume returns to the game. Verified on the Nova.
- ROM passthrough: Mm3dCore sends `nebulos.rom`; DekuiLaunchActivity skips its launcher. Majora's Mask 3D (title id 0004000000125500/125600) is
  prepared/imported on first run then started; any other 3DS game starts straight in EmulationActivity (verified with OoT3D: boots to the title).
- Saves: native SetSaveDirectoryOverrides + JNI setSaveDirectories; sdmc/nand/states are in /sdcard/_nebulos/mm3d-core/. Old
  /sdcard/mm3dport/{sdmc,nand,states} copied once (originals kept for the standalone test app). Save state verified (states/0004000000125500.01.cst).
  Note: all 3DS games share one sdmc/nand (per-title folders inside), not one folder per game.
- Frame rate: 60 fps presented (SurfaceFlinger latency), emulator 100% speed at ~6 ms/frame in Clock Town. OoT3D 100% speed, 30 fps game rate.
- Not done: OoT3D has no Nebulos library tile (catalog); non-Majora games get the fork's stock 5:3 view (the 4:3 work is Majora-specific); 3DS
  games other than Majora not tested beyond the OoT3D boot; Nebulos "ReMasked Settings" row shows as "OFF" (toggle UI).
