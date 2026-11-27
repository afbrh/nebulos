# core-smg2: Super Mario Galaxy 2 (Wii, USA SB4E01) via Astral Italian

Astral Italian (github.com/classicrob/Astral-Italian; project code CC0, an AI-agent-built continuation of the Garigari decompilation of Super Mario Galaxy 2) as a one-game Nebulos core. A native
port, NOT an emulator: the game compiled for the device (SDL3 + Aurora/Dawn on Vulkan, the same layer the Echoes/Prime ports and Dusklight use), the disc read by `nod`.
**Derived from Nintendo's code (a decompilation); no assets are in the repository. Personal use only, never publish, never push.**

## Routing
`GameSpecificCores.isSuperMarioGalaxy2` accepts the USA disc (SB4E01 revision 0) only (a `.rvz` is filed as GameCube by the scanner, so the core lists both Wii and GameCube), the one disc the port supports; PAL (SB4P01) and Japanese (SB4J01) stay with Dolphin. Galaxy 1 (RMG*) is `core-galaxy`.
The disc image is read once (ISO, GCM, CISO, GCZ, WBFS, RVZ, WIA ...): the first launch extracts the DATA partition (3,940 files, 1.34 GB, about 11 s on a Mac) into this core's own folder and every
later launch reuses it.

## Folders (nothing shared with any other game)
- `/sdcard/Android/data/<pkg>/files/native-dumps/SB4E01/{files,sys}` + `nebulos-dump.json`: the extracted disc (internal volume).
- `files/smg2/cache`: Dawn + pipeline caches. `files/smg2/support`: a link to `_Nebulos/smg2-core`: the NAND (save file), settings, controls, logs.

## Build (this Mac)
Engine work copy `../../astral-src` (local branch `nebulos-android`, never pushed). Scripts and the exact steps: `astral-src/nebulos/README.md` (working copies in `../../smg2-research/`).
Output: `libnebula_smg2.so` and `libsmg2_vkshim.so` in `astral-src/nebulos-jniLibs`; this module compiles the SDL and Aurora Java from `astral-src/build/android-deps`.

## Graphics driver
The Nova's system Adreno driver rejects most of the game's pipelines ("Failed to link shaders": only backgrounds draw). `Smg2Activity.loadTurnip` unpacks Nebulos's bundled Turnip
(`eden_turnip_driver.zip`, from `:core-eden`) and loads it with libadrenotools; the hook libraries come from the APK (other cores pack them). Under Turnip the port's ubershader is off
(`PETARI_UBERSHADER=0`; Turnip 26.2.0-R8 segfaulted compiling a variant). `PETARI_TURNIP=0` in `<external files>/runtime-env-smg2.txt` goes back to the system driver.

## Status (2026-11-26, on the Nova)
Title, file select, new file, icon choice, the opening storybook and its first walkable section work; about 60 fps there (58 presented, 59 new pictures a second over 8 s).
Controls checked: A, Start + A+B at the title, right stick = Star Pointer, left stick. Not checked: 3D galaxies, spin, sound by ear, saving and reloading, long play. Picture is 16:9.

## How it works
- `Smg2Activity` (`:smg2` process) extends SDL3's `SDLActivity` with Aurora's surface. SDL's thread asks `getArguments()` before the game starts; that waits for `prepare()` (disc check, the
  one-time extraction with progress on the Nebulos loading screen, the environment the native entry reads: `PETARI_GAME_DIR`, `ASTRAL_SUPPORT_DIR`, `PETARI_CACHE_DIR`).
- Input: router -> `Smg2Session` -> `Smg2Pad` -> ONE SDL virtual gamepad (vendor 0x5243 / product 1, `native/app/android_vpad.c`). Face buttons go by label: Nebulos A = bottom = jump, B = right, X = left = spin,
  Y = top = Start; right shoulder = spin; L2 = Z; L1 = C; right stick = Star Pointer; left stick moves. Real controllers are hidden from SDL.
