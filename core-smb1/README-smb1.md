# core-smb1: Super Mario Bros. (NES)

Static recompilation: [SuperMarioBrosNESRecomp](https://github.com/mstan/SuperMarioBrosNESRecomp) (commit de4218f) on NESRecomp's cycle runtime.
License: PolyForm Noncommercial. The native code is generated from the user's own ROM, so **`libSuperMarioBrosRecomp.so` holds game code: personal use
only, and a public release must leave this module out** (`-Pnebulos.cores=<every other core>`).

## Sources and build
- `../smb1-src`: upstream clone, local branch `nebulos-local` (also in its `nesrecomp` submodule), never pushed. Nebulos changes are in `nebulos/`
  (bridge, scripts) and under `#ifdef NEBULOS` in `nesrecomp/runner/cyc/cyc_sdl.c` and `cyc_host.c` (the same patch as core-zelda1's).
- ROM: World / USA (PRG+CHR CRC32 `d445f698`) at `../smb1-build/smb.nes`.
- Once: `../smb1-src/nebulos/rename_sdl.sh` (needs `../sm64-sdl2-orig`, SDL2 2.32.10) and `../smb1-src/nebulos/build_host.sh` (Mac recompiler). Gradle then
  builds the library from `src/main/cpp/CMakeLists.txt`, which uses the project's own CMakeLists and turns its executable into a shared library.
- Mac check without a window: `../smb1-build/mac/SuperMarioBrosRecomp ../smb1-build/smb.nes --headless --frames 180 --screenshot title.png --no-save`.

## On the device
- `files/smb1/config.ini` (the runtime's settings). The cartridge has no save memory; save states go to the shared Nebulos state folder.
- Picture: the full 256x240 frame on the 4:3 screen. The upstream add-ons (widescreen, extra characters, voxel view) are not offered.
- Buttons: A and B = jump, X and Y = run / fire, Start, Select, D-pad or left stick.
