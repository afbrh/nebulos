# core-albw: A Link Between Worlds (3DS)

The native port inside Nebulos since 2026-11-29 (before that it was its own app, `org.albw.port`). The port is 32-bit (armeabi-v7a), which a 64-bit
app process cannot load, so it runs as **a 32-bit program of its own** that Nebulos starts and shows, as NSMBU does.

## The port
- Source: `../../albw-src`, a clone of [wylew/albw-native-android](https://github.com/wylew/albw-native-android) (commit 5598aa9), itself a fork of
  [spacestate1/albw-native](https://github.com/spacestate1/albw-native) (decompiled code from 7akeem0/albw-decomp-ai, which has no license). Local
  branch `nebulos-local`, never pushed. Upstream needs the European game; the Nebulos changes build it from the **US** game.
- `albw-src/nebulos/host32/`:
  - `main.c` → `libalbw_game32.so`, the program: loads the game's library at the address its save states need.
  - `sdl.c` → `libalbw_sdl32.so`, the ~100 SDL3 calls the game uses (no Java in that process): OpenGL ES into an AImageReader, one controller,
    touches as the mouse, AAudio, pause.
  - `host.c` → `libalbw_host.so` (built by this module): starts the program, shows its frames, sends input (`link.h`).
- The game's library `libalbw.so` holds decompiled game code: **not in the app**.

## Build
    ../../albw-src/nebulos/build.sh <your US .cci>   # once: code from the ROM, SDL3 headers, the decompiled game (about 15 min)
    ../../albw-src/nebulos/build32.sh                # the program, the stand-in, libalbw.so (nebulos/out/)
    ./gradlew :app:assembleRelease
    ../../albw-src/nebulos/push.sh                   # libalbw.so + libalbw.ssmap onto the device

## On the device
- ROM: read where it is (`_ROMS`), US release only (product code CTR-P-BZLE).
- Saves `_Nebulos/albw-core/save`, the port's save states `_Nebulos/albw-core/states`.
- The game's library: `Android/data/com.noryan.nebulos/files/albw/native/`, copied into private storage at start. Port settings: `files/albw/data`
  (private).
- Back: the Nebulos menu (the game waits; Close Game). L3+R3: the port's menu (its Quit returns to Nebulos). L3+L1 save a state, L3+R1 load it
  (twice). R3 swaps to the second screen; touch works.
- 4:3: the top screen is 400x300; the corner HUD sits in the screen's corners; message boxes and menus stay in the middle. 4x internal resolution.
- Testing on a copy of the saves: `ALBW_SAVE_DIR=<folder>` in `Android/data/com.noryan.nebulos/files/albw/albw.env` (remove the file after).
  Log: `adb logcat -s albw`.

## Tested on the Nova (2026-11-29)
Title, loading a copy of the saved file, the opening scene, walking, 60 FPS, save and load a state (also after a restart), the port's menu, touch, the
second screen, the Nebulos menu (game and sound pause), Close Game, Quit game, Reset game, Home and back. The sound output opens and runs (not heard:
media volume was 0). Not checked: HD texture packs (importing a folder is not offered here), headphones plugged mid-game, long play, sleep.

Known from the port: the right-hand tabs of its menu run off the screen.

## Sharing
Personal use only: **never publish** the library or anything holding it, and leave `albw` out of public releases.
