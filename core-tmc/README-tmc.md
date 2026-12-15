# core-tmc: The Minish Cap (built on the device)

[MinishCapRecomp](https://github.com/mstan/MinishCapRecomp) (`47e8dd5`) on the [gbarecomp](https://github.com/mstan/gbarecomp) engine (`e5d49be`), in
`../../minish-src` (local branch `nebulos-local` in it and in its `gbarecomp` submodule, never pushed; push URLs disabled). Patches: `patches/`.

The app holds **no game code, graphics, sound or data, and no GBA BIOS**. On first launch (and after an app update) the device recompiles the player's own
ROM to C (`gba_recompile --plain-c`, by the port's address lists) and compiles it with TinyCC: about 7.5 s on the Nova, a 127 MB library in
`files/tmc/libgame.so`. In the first headless measurement on the Nova it ran at about 12 times full speed, with nothing left to the interpreter in the
stretches played.

## How it fits together
- `tools/gba_recompile --plain-c` (engine patch): the same translation as plain C files, exporting one `gbarecomp_module_program` instead of C++
  static registration.
- `nebulos/build.cpp` (`libtmcbuild.so`): runs the generator in the app, compiles with TinyCC (`../../ph-src/third_party/tinycc`, LGPL), links the
  result to `libminish_main.so`.
- `src/ondevice/module.cpp`: loads it and hands it to the engine (`RunOptions::builtin_program`); the linked-in tables are empty (`stub_program.c`).
- `nebulos/nebulos_bridge.cpp`: the virtual controller, pause, quit, save states, view; the game runs on a thread with a 256 MB stack.
- Engine patches for Nebulos: host requests (`RunOptions::host_poll`), `GBARECOMP_ONLY_PAD`, `GBARECOMP_PLAIN_TAIL_ARGS`, and RegisterRamReset without
  a BIOS image (the one call the engine's BIOS-less mode lacked for this game).

## BIOS
The engine's BIOS-less services are used (`--bios-hle --bios-skip-intro`); the boot logo does not play. The upstream project treats a real BIOS as the
reference, so a behaviour difference should be checked against that first.

## In Nebulos
- ROM: the USA release only (SHA-1 `b4bd50e4131b027c334547b4524e2dbbd4227130`), `.gba`.
- Save: `_Nebulos/tmc-core/saves/minishcap.sav` (EEPROM, 8 KB, same layout as mGBA's). With no save there yet, the removed emulator's `.srm` for the same
  ROM name (`retroarch-core/saves/mGBA`) is copied (only read).
- The game is always shown in 4:3 (below). There is no view row and no original picture.
- Controls: A and B by their printed letters, L1/R1, Start, Select, D-pad or left stick; the engine's own fast-forward on R2 and rewind on L2.

## The 4:3 view
240 x 180: ten rows of the room above and below the native picture, from the port's full room maps. Rooms no taller than the screen and full-screen
pictures get thin bars. The HUD stays where the game draws it. A sprite sliding in from off-screen can be seen in the bars.

Not included: the Definitive Edition mod (it needs the author's patch), the port's launcher, its wide-screen option and its developer-only extras.

## Tested on the Nova (2026-11-29)
Build on first launch, title, file select with the copied save, the opening story (outdoor areas in 4:3), walking indoors, stairs, 60 fps while walking,
menu save and load state, the 4:3 view, close and Resume. Not checked: sound by ear, combat, dungeons, the pause/map screens, in-game save then reload,
rewind and fast-forward, sleep/wake, anything past the first minutes.

## Build
Needs `../../minish-src` with submodules, `minish-src/nebulos/rename_sdl.sh` run once (SDL 2.32.10 from `../../sm64-sdl2-orig`), toml++ in
`minish-src/nebulos/deps/tomlplusplus` (`toml.hpp`, v3), TinyCC from `../../ph-src/third_party/tinycc`. NDK 28.2.13676358, CMake 3.31.6.

A Mac build of the same port, with the ROM's code linked in, is useful for testing: `cmake -S minish-src -B <dir> -DGBARECOMP_NO_UI=ON
-DMINISH_NEBULOS=ON -DMINISH_GENERATED_DIR=<gba_recompile output>`.

## Licence
PolyForm Noncommercial 1.0.0 (port and engine) with the author's extra permission for donations and advertising: free sharing only, with both notices.
See `NOTICE`.
