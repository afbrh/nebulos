# core-gb: Game Boy / Game Boy Color games (translated to C on the Mac)

[gb-recompiled](https://github.com/arcanite24/gb-recompiled) (MIT, `9150f87`) in `../../gbrecomp-src` (local branch `nebulos-local`, never pushed).
`gbrecomp` translates a ROM to C; the runtime (PPU, audio, Dear ImGui menu) and SDL2 2.32.10 (Java package renamed to `com.noryan.nebulos.core.gb.sdl` by
`nebulos/rename_sdl.sh`, run once) are compiled with it into ONE library per game, `libgbgame.so` (`nebulos/android/CMakeLists.txt`). The library holds game
code and the ROM, so **the APK holds nothing of any game**: the Mac builder (Accreator, `prep_extra._gb_library`) makes it from the player's own ROM and copies
it to `staged/gb-<slug>/` (StagedGameLibrary); one folder per game.

## Games (`GbCore.GAMES`, `prep_extra.GB_GAMES`, `games.py`)
Pokemon Red, Blue, Yellow (US), Gold, Silver, Crystal (US), Super Mario Land, Super Mario Land 2, The Legend of Zelda: Link's Awakening DX.
Tested on the Nova: Super Mario Land (see the dated notes in memory). Blue and Gold: not owned, never run. The generator is not tied to a revision, but the
Accreator only recognises the dumps listed in `games.py` (by SHA-1).

## Nebulos changes in gbrecomp-src
- `runtime/src/platform_sdl.cpp`: `nebulos_frame_hook` (under `NEBULOS`) once per frame: pause while the Nebulos menu is open, save states between frames.
- `nebulos/nebulos_bridge.c`: JNI (`GbNative`): SDL virtual controller, pause, save states. `nebulos/android/CMakeLists.txt`: the per-game library.

## On the device
Saves: `_Nebulos/gb-core/saves/<slug>/` (`--save-dir`). Buttons: Nebulos A = Game Boy A, B = B (X and Y repeat them), Start, Select, D-pad or left stick.
Picture: 160x144 scaled to the screen height (gbrecomp's own scaling).

## Licence
gb-recompiled is MIT. The libraries are made from the player's own game: personal use only, never shared.
