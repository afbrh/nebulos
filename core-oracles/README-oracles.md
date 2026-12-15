# core-oracles: Oracle of Ages and Oracle of Seasons (built on the device)

The engine of [oracles-decomp](https://github.com/kirby-letsgo/oracles-decomp) (GPL-3.0) at `3744aaf` (v1.0.13), in `../../oracles-src`, local branch
`nebulos-local` (never pushed; push URL disabled), **without its hand-written game code**. The app holds no game code, graphics, sound or data: on first
launch (and after an app update) the device translates the player's own ROM to C and compiles it with TinyCC (about 1.6 s on the Nova, a 44 MB library
in `files/oracles/<game>/libgame.so`). Whatever that module does not cover runs on the port's SM83 interpreter, from the same ROM.

## How the build works
- `src/ondevice/plan/<game>.plan`: addresses only (where each routine starts, jump-back points, code copied to RAM). Made on a computer by
  `tools/ondevice_plan.py` from the port's address lists, code map and the ROM.
- `src/ondevice/translate.cpp` (in `liborabuild.so`, with TinyCC from `../../ph-src/third_party/tinycc`, LGPL): the on-device translator, giving the same C
  as the port's `tools/transliterate.py` (with the changes listed in `ondevice_plan.py`).
- `src/ondevice/module.[ch]`: the engine loads the module, takes its routine table, and answers "are the threads parked" for save states.
- Left out of the app: all of `src/game` but `syms.c`, `cyc.c` and headers (addresses, symbol names, cycle counts).
- Check: `tools/ondevice_check/check.sh AGES.gbc SEASONS.gbc 2000` on a computer: both translators write the same C for 43,936 routines, and both whole
  console-verified movies (289,518 and 321,712 frames) match the original code at every checkpoint, with a state save and reload every 2,000 frames
  (passed 2026-11-29).

## X and Y items, fast text (always on)
The port's own extras, back without its game code. `src/game/features.c` (the port author's logic, working on the game's memory) is compiled into the
engine. Where the port wired it into its rewritten routines, the plans mark the address and the built game looks in on the engine
(`src/ondevice/patches.c`, six small changes at eight places in Seasons and ten in Ages): a call before one instruction that adjusts a register, or, at
two conditional branches, the flags that branch goes by. With an extra off, nothing changes. `func_4553__getLinkWalkingAnimation`, which the port's code
map leaves out, is translated too, since one of the places is inside it.

- In the inventory, X or Y takes the highlighted item; in play it uses that item while held. The status bar shows both at its ends.
- Each line of a text box appears at once.
- The choice of items is kept in `item_buttons` beside the battery save.

Compared with the original port (its hand-written code) on 2026-11-29: from 193 points of the Ages movie and 214 of the Seasons movie, 3,000 frames of
scripted random play each, with the extras on and off, the machine's state matched every 10 frames at every point but a few. All 13 that did not (some with
the extras off) started from a saved snapshot, and each matched exactly when reached by playing the movie instead. The harness was a temporary one.

## What the app still carries
Addresses, symbol names and tile/room table locations from the community disassembly (`syms.c`, `hooks.h`, `wide/room.c`, the plans). A search of the
app's Oracle libraries and build files for runs of ROM bytes finds only plain counting sequences. This is not legal advice; GPL-3.0 means the source
goes with any copy that is shared.

## Off in this build
Quick swap and fast menus (in the engine, not switched on: not asked for). Off-screen sprite reporting (it lived in the hand-written code), so a character
partly beyond the original 160 pixels may be missing from a side strip. European ROMs (no plan).

## Local changes to oracles-src
- `CMakeLists.txt`: `NEBULOS_SDL3_STATIC`, `NEBULOS_VPAD_SOURCE` (the Nebulos build: `liboracles_main.so`, `src/sync/http_none.c`: no network),
  `NEBULOS_TCC_DIR` (`liborabuild.so`, the engine without `src/game`).
- `src/platform/nebulos.[ch]`, `app.c`: Nebulos' menu holds the game, asks for states and quit; fixed settings and button bindings; save path from
  `NEBULOS_ORACLES_SAVES`, module from `NEBULOS_ORACLES_MODULE`; no touch controls, second screen or save sync; the whole screen.
- `src/wide/`: the 4:3 view (`WIDE_4_3`, 192 x 144).

## In Nebulos
- ROMs: the USA release of both games, by SHA-1 (`OraclesRom`), `.gbc` files.
- Data: `files/oracles/<ages|seasons>`; battery saves `_Nebulos/oracles-core/saves/<game>/sram.sav`. With no save there yet, the
  removed emulator's `.srm` for the same ROM name (`retroarch-core/saves/mGBA`) is copied (only read).
- Both games are always shown in 4:3 (below). There is no view row and no original picture.
- Controls: buttons by their printed letters (A is A, B is B; X and Y hold an item each), Start and Select as the game's, left stick or D-pad, hold R2 to fast-forward.

## The 4:3 view
The game draws 160 pixels; the port's room renderer adds 16 pixels each side from the neighbouring rooms. Title, file select and other full-screen
pictures keep their own width: flat edges carry their colour on, detailed ones leave black bars.

A neighbouring area can have colours of its own (Yoll Graveyard, purple, east of Ages' starting forest). The original never shows both at once; here the
sliver takes the colours on screen, matched along the edge (patch 0002). Checked on the Mac by warping through 71 Ages and 50 Seasons areas before and
after: the middle 160 pixels are identical, and seams that changed look continuous; a few snowy Seasons neighbours still show a slightly off block.

## Tested on the Nova (2026-11-29, built-on-device version)
Both games built in 1.6 s and played from the title into play at 60 fps; Ages with the user's save, walking between areas, save and load state, close and
resume; Seasons with the old emulator save. Not checked: sound by ear, dungeons, inventory and map, R2, sleep/wake, in-game save then reload.

## Build
Needs `../../oracles-src`, TinyCC from `../../ph-src/third_party/tinycc`, and recomp-common's static SDL3 (`recomp-common/build_sdl_static.sh`). NDK 28.2.13676358, CMake 3.31.6.
