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
