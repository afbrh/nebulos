# core-emerald: Pokémon Emerald (built on the device)

[EmeraldRecomp](https://github.com/mstan/EmeraldRecomp) (0.1.8) on the [gbarecomp](https://github.com/mstan/gbarecomp) engine (`63af0ae`), in
`../../emerald-src` (local branch `nebulos-local`, never pushed; the engine copy in `emerald-src/gbarecomp` carries the Nebulos patch, also saved in `patches/`).

Same recipe as `core-tmc`: the app holds **no game code, graphics, sound or data, and no GBA BIOS**. On first launch (and after an app update) the device
recompiles the player's own ROM to C (`gba_recompile --plain-c`, by the port's address lists in `variants/emerald/`) and compiles it with TinyCC into
`files/emerald/libgame.so`.

## Differences from core-tmc
- The engine is newer (the port pins `63af0ae`); the Nebulos engine patch was forward-ported (RegisterRamReset without a BIOS exists upstream now).
- The port's recompile takes extra inputs: `game.toml`, `symbols/BPEE_symbols.toml`, `BPEE_reviewed_seeds.toml`, `imported_symbols.tsv`,
  `imported_data_symbols.tsv` (assets under `emeraldbuild/variants/emerald`). `--max-functions 65536`.
- The port's RAM-code hook (`src/emerald_ram_dispatch.h`) calls routines of the generated game; `nebulos/emerald_nebulos_main.cpp` looks them up by name
  in the built library (`emerald::game_symbol`).
- No launcher, touch controls, netplay or widescreen view in this build (the port's `src/main.cpp` is replaced by `nebulos/emerald_nebulos_main.cpp`).

## In Nebulos
- ROM: the USA release only (SHA-1 `f3ae088181bf583e55daf962a92bb46f4f1d07b7`), `.gba`.
- Save: `_Nebulos/emerald-core/saves/emerald.sav` (128 KB flash).
- Controls: A and B by printed letter, L1/R1, Start, Select, D-pad or left stick; the engine's fast-forward on R2 and rewind on L2.

## Build
Needs `../../emerald-src` with `nebulos/rename_sdl.sh` run once (SDL 2.32.10 from `../../sm64-sdl2-orig`), toml++ in `emerald-src/nebulos/deps/tomlplusplus`,
TinyCC from `../../ph-src/third_party/tinycc`. NDK 28.2.13676358, CMake 3.31.6.

## Licence
PolyForm Noncommercial 1.0.0 (port and engine): free sharing only, with the licence and PERMISSIONS notices (see `../../emerald-src/LICENSE`, `PERMISSIONS.md`).
