# core-ph: The Legend of Zelda: Phantom Hourglass (native recompilation)

[phantom-hourglass-recomp](https://github.com/dguillot-gh/phantom-hourglass-recomp) (GPL-3.0) at `f5be10a`, in `../../ph-src`, local branch
`nebulos-local` (never pushed; push URL disabled), with melonDS `906e9eb` as its submodule. The game's ARM9 code is recompiled to C **on the device from
the player's ROM** and compiled with TinyCC, so the app holds no game code.

## Local changes to ph-src
- `third_party/CMakeLists.txt`: `NEBULOS_SDL3_STATIC` uses Nebulos' static SDL3 (3.4.16, recomp-common) instead of downloading 3.4.18.
- `frontend/CMakeLists.txt`: `NEBULOS_VPAD_SOURCE` adds the virtual gamepad; the library is `libph_main.so`.
- `main.cpp`, `pad_input.hpp`, `android_bridge.cpp`: a pause for Nebulos' menu and a save-state outcome to wait on.

Not used from the port's Android app: its launcher, on-screen pad, menu, update checker (network) and the optional on-phone clang.

## In Nebulos
- ROMs: the USA and Europe dumps the port lists, clean or D-pad patched. A dump that differs only in the unused header area (0x200-0x4000) is
  accepted: that area is zeroed in the core's own copy (`PhRom`); the user's file is never written.
- First launch builds the game (`files/ph/game`); it is built again after any app update or when the ROM file changes.
- Saves: `_Nebulos/ph-core/saves/<azee|azep>.sav`. With no save there yet, a save the removed WatermelonDS core left for the same ROM file name is copied (only read).
- Save states: the port's own, copied to the shared Nebulos state folder. Menu rows: Screen (Touch/Top/Both), Corner Map (bottom right, off at first), HD Text.
- Controls: left stick or D-pad move Link; A/B/X/Y/L/R as the DS; Start taps the game's Menu button; L3 or R2 other screen; L2 or R3 blow into the
  microphone; hold Select to close the lid; the touchscreen is the stylus.

## Build
Needs `../../ph-src` (clone, `git submodule update --init third_party/melonDS`) and recomp-common's static SDL3 (`recomp-common/build_sdl_static.sh`).
NDK 28.2.13676358, CMake 3.31.6.
