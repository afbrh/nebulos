# :core-sly - Sly Cooper trilogy (PS2) via SafeHouse

SafeHouse (github.com/FridiNaTor1/SafeHouse; native ports of Sly 1 (ProjectCane), Sly 2 and Sly 3 (decompilations); **no license file: personal use only, never publish**) as built from `../../safehouse-src`.
One core, three games, picked by the disc serial (`SlyCore.SERIALS`: SCUS-97198 Sly 1, SCUS-97316 / SCES-52529 Sly 2, SCUS-97464 Sly 3).

How it works: `SlyActivity` (Nebulos side) starts SafeHouse's own launcher program without its window (`DirectActivity`, process `:slydirect`) first with `--install <disc>` (SafeHouse's extractor converts the
disc into the app's files folder, once), then `--play <game>` (SafeHouse's `GameActivity`, process `:slygame`). It also unpacks Nebulos's Turnip driver (recomp-common asset) into
`files/drivers/` and selects it: with the stock Adreno driver every Sly game draws a black screen on the Nova. It closes when the game process ends. No Nebulos in-game menu or save-state yet (SafeHouse's own pause menu and saves are used).

## Rebuilding (stage.py)
1. SafeHouse sources: `safehouse-src` (recursive clone, local only). Local changes: SDL2's Java package `org.libsdl.app` -> `org.slysdl.app` in `build/android-deps/sources/SDL-release-2.30.11` (rebuilt with `cmake --build build/android-deps/arm64-v8a/sdl2-build && cmake --install ...`),
   `scripts/android/build-package.py` darwin NDK path, `android/build.gradle` AGP 9.2.1 (needs gradle 9.4.1 here).
2. Native libraries: `python3 scripts/android/build-package.py --sdk ~/Library/Android/sdk --gradle <gradle 9.4.1> --java-home <JDK17> --parallel 8 --no-bentley --native-only` (PATH needs a macOS `ionice` shim: `safehouse-work/shim/ionice` drops `-c3`, and cmake 3.31.6).
3. `python3 core-sly/stage.py` copies SafeHouse's Java and libraries into `core-sly/staged/` (SDL package renamed; libSDL2/avcodec/avformat/avutil/swscale/hook libraries renamed in place with same-length names so they do not clash with the other cores).
4. `./gradlew :app:assembleRelease`.

## Storage (Nova)
Installs go to the app's private files: Sly 1 ~3 GB, Sly 2 ~4.8 GB, Sly 3 ~3.6 GB (it keeps a copy of the disc), plus the Accreator disc copy (3 GB each). SafeHouse refuses to install with less than ~6 GB free.
