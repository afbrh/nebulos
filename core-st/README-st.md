# core-st: The Legend of Zelda: Spirit Tracks (native recompilation)

[spirit-tracks-recomp](https://github.com/dguillot-gh/spirit-tracks-recomp) (GPL-3.0) at `6cc87d9` (v0.4.0), in `../../st-src`, local branch
`nebulos-local` (never pushed; push URL disabled), with melonDS `906e9eb` as its submodule (cloned from `../../ph-src`'s copy). The sister of
`core-ph`: the same engine. The game's ARM9 code is recompiled to C **on the device from the player's ROM** and compiled with TinyCC, so the app
holds no game code. Its addresses come from the [zeldaret/st](https://github.com/zeldaret/st) decompilation.

**Not run with a game yet** (2026-11-29): the only dump at hand is USA 1.1, which the port does not accept.

## Local changes to st-src
- `third_party/CMakeLists.txt`: `NEBULOS_SDL3_STATIC` uses Nebulos' static SDL3 (recomp-common) instead of downloading it.
- `frontend/CMakeLists.txt`: `NEBULOS_VPAD_SOURCE` adds the virtual gamepad; the library is `libst_main.so`.
- `main.cpp`, `pad_input.hpp`, `android_bridge.cpp`: a pause for Nebulos' menu and a save-state outcome to wait on.
- `main.cpp`: a gamepad's Start taps the game's Menu button on Android too (upstream compiles that out there).

Not used from the port's Android app: its launcher, on-screen pad, menu, update checker (network) and the optional on-phone clang.

## In Nebulos
- ROMs: USA 1.0 (clean, D-pad or D-pad + QoL patch) and Europe revisions 0 and 1, by SHA-1 (`StRom`). **USA 1.1 is not supported by the port.** A dump
  that differs only in the unused header area (0x200-0x4000) is accepted: that area is zeroed in the core's own copy; the user's file is never written.
  Europe is untried upstream.
- First launch builds the game (`files/st/game`); it is built again after any app update or when the ROM file changes.
- Saves: `_Nebulos/st-core/saves/<bkie|bkip>.sav`. With no save there yet, a save the removed WatermelonDS core left for the same ROM file name is
  copied (only read). That save was made with a 1.1 ROM; whether 1.0 loads it is not checked.
- Save states: the port's own, copied to the shared Nebulos state folder. Menu rows: Screen (Touch/Top/Both), Corner Map (bottom left, off at first),
  HD Text.
- Controls: D-pad or left stick (analog) move Link (the port's native controls); A talks / picks up / rolls, B swings the sword, Select + a direction
  does the game's old D-pad actions, Start taps the Menu button; L3 or R2 other screen; L2 or R3 blow into the microphone (the port's recorded breath);
  the touchscreen is the stylus. The DS lid is not mapped.

## Build
Needs `../../st-src` (clone, then `third_party/melonDS`) and recomp-common's static SDL3 (`recomp-common/build_sdl_static.sh`).
NDK 28.2.13676358, CMake 3.31.6.
