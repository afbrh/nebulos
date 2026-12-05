# :core-gow - God of War (PS2, USA SCUS-97399) via god-of-war-recomp

Started 2026-12-04. Not an emulator: the game's program (`SCUS_973.99`) is statically recompiled to C++ by PS2Recomp, and the PS2 hardware it talks to is replaced by
native code (runtime by Waffle565 / KIexster, GPL-3.0). One-game core, routed by the disc serial `SCUS-97399` ([GowCore.SERIALS]); ARMSX2 is gone, so this is the
only core for the game. Needs the player's own disc: nothing from it is ever in the APK.

| Thing | Where |
|---|---|
| Port repository (config, overrides, disc extractor) | `../gow-recomp-src` (clone of github.com/KIexster/god-of-war-recomp, never pushed) |
| Runtime + Android work tree | `../gowport-work/PS2Recomp` (PS2Recomp @ c5a9d02 + the port's 62 patches + local commits: arm64/sse2neon fixes, GLES 3.2 GS renderer, Nebulos embed layer), `../gowport-work/build-android` (NDK build), `../gowport-work/build` (Mac build: `ps2_recomp` recompiler) |
| Patches against the port's own tree | `patches/gow-android-nebulos.patch` (what the local commits changed) |
| Native build | `native/build.sh` -> `native/gamelib/libps2EntryRunner.so` (git-ignored; NOT in the APK) + `libc++_shared.so` |
| Loader | `src/main/cpp/gow_loader.c` -> `libgow_loader.so` (the APK's only native code): NativeActivity loads it, it opens `<files>/gow/game/libps2EntryRunner.so` (staged by the Mac builder) |
| Mac builder | `mac-builder/prep_extra.py` `_prepare_gow`: extracts the disc into `<app external files>/gow/disc` (each file at its disc sector, `.disc_layout`, `IOP_MOD/`), recompiles + compiles the library (cached per disc and engine id) |
| Process | `:gow` (`GowActivity`, a NativeActivity whose window surface is given back to a SurfaceView; the picture goes to the runtime through `GowNative.nativeSurfaceCreated`) |
| Input | Nebulos router -> `GowSession` -> JNI masks -> `ps2_pad.cpp` (`ps2xNebulosPad`) |
| Saves | memory card image `<_Nebulos>/gow-core/memcards/Mcd001.ps2` (`GOW_MC0`) |

## Renderer (GLES 3.2)
`gs_gl.cpp` has a `GOW_GLES` EGL path (ES 3.2 context, own thread, RAM presentation to raylib's window); `gs_hw_backend.cpp` rewrites the shaders' `#version 430 core` to
`#version 320 es` with GL_EXT_blend_func_extended + GL_NV_shader_noperspective_interpolation (both on Adreno 7xx), and replaces `glTextureBarrier` with a snapshot of
the render target (`feedbackColor`). Known gaps: depth read-back (`glReadPixels` of depth, ES cannot) so shadow volumes may be wrong.

## Status (2026-12-04)
Standalone test app (com.noryan.gowtest) booted the title screen on the Nova. Nebulos integration just written: builds and on-device behaviour untested (see the end of this file for the latest).
No host pause of the game (the Back menu opens over the running game, sound muted). Data is the extracted disc (~8.8 GB) on the device's internal storage.
