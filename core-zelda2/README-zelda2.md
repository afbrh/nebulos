# core-zelda2: Zelda II - The Adventure of Link (NES, built on the device)

[NESRecomp](https://github.com/mstan/NESRecomp)'s cycle runtime (the engine of the Zelda 1 core, commit `39255ea` plus the Nebulos changes) with a
recompilation of the player's own ROM, in `../../zelda2-src` (local branch `nebulos-local`, and the same in its `nesrecomp` clone; never pushed).
Patches: `patches/`.

The app holds **no game code, graphics, sound or data**. On first launch (and after an app update) the device turns the ROM's 6502 code into C and
compiles it with TinyCC into `files/zelda2/libgame.so`.

## How it fits together
- `config/cyc_seeds.txt`: where the instructions are, as bank and address. Made by `tools/seeds.py` from the CC0 disassembly
  [z2disassembly](https://github.com/FiendsOfTheElements/z2disassembly) (`c4c3a4c`), each entry checked against the ROM; `config/cyc_seeds_extra.txt`
  adds addresses the disassembly keeps as data but test play ran. Addresses only.
- `nebulos/build.c` (`libzelda2build.so`): NESRecomp's recompiler, then TinyCC (`../../ph-src/third_party/tinycc`), linked to `libzelda2_main.so`.
- `nebulos/program_table.c` + `NESRECOMP_ONDEVICE` in `runner/cyc/cyc_recomp.h`: the built game hands the engine one table instead of being linked in.
- `nebulos/nebulos_bridge.c`: virtual controller, the second controller, pause, save states, and loading the built game.
- Anything not compiled runs in the runtime's interpreter, and every compiled byte is checked before it runs.

## In Nebulos
- ROM: the USA release only (SHA-1 of the file without its 16-byte header `11333adb723a5975e0ecca3aee8f4747aa8d2d26`).
- Save: `_Nebulos/zelda2-core/saves/zelda2.sav` (the cartridge's 8 KB RAM, written every 5 s when it changed, when the menu opens and when the app goes
  to the background). No save is copied from an emulator.
- Picture: the full 256x240 frame on the 4:3 screen.
- Controls: A jumps, B or Y swings the sword, Start, Select, D-pad or left stick. The game saves and quits with Up + A on the NES's second controller from
  the pause screen: here, **Start, then L1 + R1**.

## Checked on the Mac (2026-11-29)
Headless: title, file select, name entry, North Castle, overworld, side-view fights. Four runs of 60,000 frames of random play matched the interpreter
frame for frame; with the extra addresses none of those runs used the interpreter.

## Tested on the Nova (2026-11-29)
Built on first launch in under 1 s (a 12 MB `libgame.so`), not rebuilt on the next. Title, file select, name entry, North Castle (walk, jump, sword), the
pause screen, L1 + R1 to the Continue/Save screen, Save, the file still there after close and relaunch, the overworld (606 frames, none dropped, in a
10 s walk), menu save and load state, close. The thin black strips at the overworld's sides are the game's own. Not checked: sound by ear, side-view
fights on the device, palaces, anything past the first screens, sleep/wake.

## Build
Needs `../../zelda2-src`, `zelda2-src/nebulos/rename_sdl.sh` run once (SDL 2.32.10 from `../../sm64-sdl2-orig`) and TinyCC from
`../../ph-src/third_party/tinycc`. NDK 28.2.13676358, CMake 3.31.6. The address list: `python3 -I tools/seeds.py DISASSEMBLY ROM config/cyc_seeds.txt`.
Mac check without a window: `cmake -S nesrecomp/runner/cyc/project -DNESRECOMP_ROM=... -DNESRECOMP_GAME_CONFIG=config/game.toml
-DNESRECOMP_CYCLE_SEEDS=config/cyc_seeds.txt -DNESRECOMP_HEADLESS=ON -DNESRECOMP_PPU_IMPL=HLE -DNESRECOMP_APU_OPERATION=ON
-DNESRECOMP_NATIVE_WAIT_LOOPS=ON`, then run it with `--frames`, `--input`, `--hash-out` and compare with `--interp-only`.

## Licence
PolyForm Noncommercial 1.0.0 (the engine): free sharing only, with the licence and its permission statement. See `NOTICE`.
