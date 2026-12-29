# core-tphd: The Legend of Zelda: Twilight Princess HD (Wii U, USA version 81)

[twilight-princess-hd-recomp](https://github.com/AsadSi/twilight-princess-hd-recomp) (commit 1f208ec, MPL-2.0, a fork of ZeldaWWHDRecomp), a static
recompilation: NOT an emulator. Upstream builds for macOS; Android is ours (work in `../../tphd-src`, local branch `nebulos-local`, never pushed).
**The built library holds the game's translated code: personal use only, never publish; leave `tphd` out of public releases.**
It is the only Twilight Princess core (the GameCube Dusklight core was removed on 2026-12-01).

## Build (this Mac)
1. `code/Zelda.rpx` from the user's `.wua` into `../../tphd-src/game/code/` (SHA-256 28922198...12a9), then
   `python3 tools/recomp/recomp.py game/code/Zelda.rpx build/gen` (a few seconds).
2. `../../tphd-research/build_android.sh` (NDK 29, android-33; SDL 3.4.18, glslang, LZ4 and zstd from copies already on the Mac, nothing downloaded).
3. `../../tphd-research/package.sh`, then `./gradlew :app:assembleRelease`.

## Android changes
- `runtime/src/android/nebulos_vpad.c` (the one virtual gamepad), `TPHD_HOME` as the game's folder, the library's own name `tphd_main`.
- SDL's Java glue renamed `dev.tphd.sdl` (`../../tphd-research/java`).

## On the device
- First launch: the project's extractor unpacks title 000500001019e500_v81 from the `.wua` into `Nebulos-gamedata/000500001019e500_v81/game`
  on the card (about 4.6 GB).
- Saves `_Nebulos/tphd-core/save`; settings and shader caches `Android/data/com.noryan.nebulos/files/tphd/config`; log: `adb logcat -s wwhd`.
- Defaults: the game's own 16:9 picture at the top of the screen (2026-12-29; it was shaped to the screen), 60 fps by interpolation (the game logic stays at 30). Buttons by label (A is A).
- Controller: on the first start choose **Wii U Pro Controller** on the game's Controller Selection screen (left stick right, A). One screen then;
  Start = items, D-pad up = map, D-pad down = Collection / Save / Options.
- Never swap the engine's Pro Controller switch for a fixed choice: `WWHD_PRO_CONTROLLER` (set to anything, even "0") only offers it, the game
  reads the GamePad until it is chosen, and it waits for a KPAD connection report (`runtime/src/hle/padscore.cpp`, `system_stubs.cpp`).
- 4:3 HUD (`runtime/src/aspect.cpp`, `draw_wide`): upstream only widens it; on a narrower screen each compact HUD piece in the top or bottom
  third moves out to the screen edge, and the minimap and item counts with it.
- 4:3 fix (`runtime/src/aspect.cpp`, `hook_02A95A78`): the field map's clip rectangle ignored the taller screen and sat 120 px too high.

## Status (2026-11-30, on the Nova)
Verified: first-launch extraction (about 14 min), title, Controller Selection, new game, opening scenes, walking and camera, items, province and
Hyrule maps, Collection, saving and loading, Back menu / Close Game, 60 frames presented a second, about 0.8 GB of memory, 4:3 in play (cutscenes
keep bars; menus are 16:9 in the middle).
Not checked: sound, dungeons (their maps included), combat, Wolf Link, aiming (motion), long play. Faint ghost lettering shows under the name
entry keyboard (cosmetic).

## Testing
`../../tphd-research/launch.sh` starts it from the list; `deploy.sh <pid of the test copy>` refuses while any other game runs. adb input through
`sendevent /dev/input/event7`.
