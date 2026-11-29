# core-oracles: Oracle of Ages and Oracle of Seasons (native port)

[oracles-decomp](https://github.com/kirby-letsgo/oracles-decomp) (GPL-3.0) at `3744aaf` (v1.0.13), in `../../oracles-src`, local branch
`nebulos-local` (never pushed; push URL disabled). A hand-written native C port of both games, made from the community disassembly. It is not a
static recompilation and has no CPU emulator. The game logic is C in that source (so it is in the app's library); graphics, sound and data are read
from the user's ROM, whose code bytes the port zeroes in its cache. A sample of the ROMs' bytes was not found in the built library.

The disassembly submodule (`ref/oracles-disasm`) is not needed to build the Android library and was not downloaded.

## Local changes to oracles-src
- `CMakeLists.txt`: `NEBULOS_SDL3_STATIC` uses Nebulos' static SDL3 instead of downloading it; `NEBULOS_VPAD_SOURCE` makes the Nebulos build
  (`liboracles_main.so`, `ORACLES_NEBULOS`, `src/sync/http_none.c`: no network).
- `src/platform/nebulos.[ch]`, `app.c`: Nebulos' menu holds the game (the port's pause path), asks for states and quit; fixed settings and button
  bindings; save path from `NEBULOS_ORACLES_SAVES`; no touch controls, second screen or save sync; the whole screen (no safe area).
- `src/wide/`: the 4:3 view (`WIDE_4_3`, 192 x 144).

## In Nebulos
- ROMs: USA and Europe of both games, by SHA-1 (`OraclesRom`), `.gbc` files (the library does not offer the port's zip support).
- Data: `files/oracles/<ages|seasons|ages-eu|seasons-eu>`; battery saves `_Nebulos/oracles-core/saves/<game>/sram.sav`. With no save there yet, the
  removed emulator's `.srm` for the same ROM name (`retroarch-core/saves/mGBA`) is copied (only read).
- Menu rows: View (4:3 / Original), X/Y Items (an item each on X and Y), Fast Text. All shared by both games.
- Controls: buttons by their printed letters (A is A, B is B), Start and Select as the game's, left stick or D-pad, hold R2 to fast-forward.

## The 4:3 view
The game draws 160 pixels; the port's room renderer adds 16 pixels each side from the neighbouring rooms. Title, file select and other full-screen
pictures keep their own width: flat edges carry their colour on, detailed ones leave black bars.

A neighbouring area can have colours of its own (Yoll Graveyard, purple, east of Ages' starting forest). The original never shows both at once; here the
sliver takes the colours on screen, matched along the edge (patch 0002). Checked on the Mac by warping through 71 Ages and 50 Seasons areas before and
after: the middle 160 pixels are identical, and seams that changed look continuous; a few snowy Seasons neighbours still show a slightly off block.

## Tested on the Nova (2026-11-29)
Both games from the title into play; Ages new file, walking between rooms, Nebulos menu, both views, save and load state, X/Y boxes (empty), Home
and return, close; Seasons with the old emulator save, walking, 59.6 fps measured, close. Not checked: sound by ear, dungeons, menus and map inside
play, items on X/Y, Fast Text's effect, R2, sleep/wake, in-game save then reload, European ROMs, linked-game secrets.

## Build
Needs `../../oracles-src` and recomp-common's static SDL3 (`recomp-common/build_sdl_static.sh`). NDK 28.2.13676358, CMake 3.31.6.
