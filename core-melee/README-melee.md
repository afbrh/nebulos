# :core-melee - Super Smash Bros. Melee (GameCube, NTSC 1.02) via Melee Unlocked's Source Port

Melee Unlocked (github.com/hero88go/melee-unlocked, GPL-3.0) is a native build of Melee: the doldecomp/melee decompilation compiled to a library, with a host runtime around it. This core is that
Source Port ported to Android arm64. It is NOT an emulator. One-game core: `MeleeCore.isMeleeGameId` claims GALE01 (revision 2 only: the host refuses other revisions). The disc can be an ISO or a CISO.

## Pieces
| Thing | Where |
|---|---|
| Port sources (local, never pushed; origin is the real project) | `../meleeunlocked-src` (patched submodule `sourceport/extern/melee`), Android bits in `port/android/` |
| Game library `libmelee_game.so` (decompiled game, GCC aarch64 bare metal, ~9 MB) | built by the Accreator (`mac-builder/prep_extra.py _prepare_melee`, Homebrew `aarch64-elf-gcc`), staged via StagedGameLibrary (NOT in the APK) |
| Host + GLES renderer `libmelee_main.so`, SDL `libSDL2melee.so` | `meleeunlocked-work/build-android`, staged here by `stage.py` |
| SDL Java (package renamed `org.meleesdl.app`) | `meleeunlocked-work/deps/SDL2-melee`, staged by `stage.py` |
| Shader translation (HLSL -> SPIR-V -> GLSL ES 3.20, in process) | glslang + SPIRV-Cross static libs in `meleeunlocked-work/deps/install-arm64` |
| Process | `:melee` (`MeleeActivity`, an SDLActivity) |

## How it works
- The game keeps real 32-bit pointers, so the console's memory sits at 0x80000000..0x84000000. Android's runtime (ART) reserves its large-object space over that range; `port/android/elf_loader.cpp` takes the
  window out of it (only when that one anonymous ART mapping covers it) and loads `libmelee_game.so` with its own ELF loader (fixed base 0x82800000, libc imports from bionic, no dlopen).
- Draws: the Linux host's GX renderer (`renderer_gl.cpp`) on OpenGL ES 3.2 (`__ANDROID__` branches). Audio and controllers: SDL.

## Build
1. `cd meleeunlocked-src && python3 tools/prepare_native_sources.py --decomp sourceport/extern/melee`; game library: Accreator, or `cmake -S sourceport/game -B ../meleeunlocked-work/build-game -G Ninja -DCMAKE_TOOLCHAIN_FILE=.../sourceport/cmake/android-arm64-gcc.cmake -DMELEE_CPU_BASELINE=NONE -DMELEE_DOUBLES=OFF -DYOUGAME_RANKED_BRANCH=OFF -DCMAKE_BUILD_TYPE=Release` then target `melee_game`.
2. Host: `cmake -S port/android -B ../meleeunlocked-work/build-android -G Ninja -DCMAKE_TOOLCHAIN_FILE=<NDK 29>/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-30 -DMELEE_SDL_SRC=.../deps/SDL2-melee -DMELEE_DEPS=.../deps/install-arm64`, target `melee_main`.
3. `python3 core-melee/stage.py`, then `./gradlew :app:assembleRelease`.

## Status (2026-12-05, Retroid Pocket Nova)
Boots from the Nebulos list, opening movie, title, main menu and a character select screen; controller buttons and stick work (SDL game controller); about 60 simulation frames per second.
Not done: a full match played, audio by ear, saves, the Nebulos Back menu / controller router, Training Mode's extra modules (undefined `tmce_*` imports), shader cache warm-up (first run translates shaders live),
the development-only per-build shader cache name in `renderer_gl.cpp`, a clean shutdown path, aspect/frame-rate options.
