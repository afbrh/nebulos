# core-metroid1: The Legend of Zelda (NES)

Static recompilation: [LegendOfZeldaNESRecomp](https://github.com/mstan/LegendOfZeldaNESRecomp) (commit e74111f) on NESRecomp's cycle runtime.
License: PolyForm Noncommercial. The native code is generated from the user's own ROM, so **`libmetroid1_main.so` holds game code: personal use only, and
a public release must leave this module out** (`-Pnebulos.cores=<every other core>`).

## Sources and build
- `../metroid1-src`: upstream clone, local branch `nebulos-local` (also in its `nesrecomp` submodule), never pushed. Nebulos changes are in `nebulos/`
  (bridge, scripts), under `#ifdef NEBULOS` in `nesrecomp/runner/cyc/cyc_sdl.c` and `cyc_host.c`, and the `usa11` profile.
- ROM: USA **V1.1** (payload CRC32 `eaf7ed72`) at `../metroid1-build/zelda.nes`. Upstream targets V1.0; the `usa11` profile drops the five add-on hook
  sites that differ (`ZELDA_USA11`). The upstream add-ons (widescreen view, voxel, HD pack) are not offered.
- Once: `../metroid1-src/nebulos/rename_sdl.sh` (needs `../sm64-sdl2-orig`, SDL2 2.32.10) and `../metroid1-src/nebulos/build_host.sh` (Mac recompiler and
  the accepted-image table). Gradle then builds the library from `src/main/cpp/CMakeLists.txt`.
- Mac check without a window: `../metroid1-build/mac/LegendOfZeldaNESRecomp ../metroid1-build/zelda.nes --headless --frames 600 --screenshot title.png`.

## On the device
- `files/metroid1/config.ini` (the runtime's settings); `saves/` links to `_Nebulos/metroid1-core/saves` (`zelda.sav`, the 8 KB cartridge RAM, written
  every 5 s when it changed, when the menu opens and when the app goes to the background). Save states: the runtime's snapshots in the shared folder.
- Picture: the full 256x240 frame on the 4:3 screen (5x by 4x on the Nova, whole pixels).
- Buttons: A = A, B and Y = B, Start, Select, D-pad or left stick.
