# core-mpr: Metroid Prime Remastered (native)

[PrimeRecomp](https://github.com/gminustwo/primerecomp) (MIT; a fork of LAS Recomp) at `d86293a` (v0.1.4), in `../../primerecomp-src`, local branch
`nebulos-local` (never pushed; push URL disabled). The patch is in `patches/`.

Upstream builds the game's code on a computer (a recompiled library). Here the game's own ARM64 code runs directly on the CPU from the user's files,
so the app holds **no game code** and nothing is compiled on the device.

## Local changes to primerecomp-src
- `runtime/native.c`, `native_gate.S` (from the Nebulos / TOTKDroid runtime, same family): direct execution. `tools/patches.py`'s instruction fixes
  are made at the same addresses (each instruction is checked: another game version stops with a message). `dispatch.c`: function overrides patch the
  vtable pointers.
- Turnip through libadrenotools and volk (`android_driver.c`); features the driver lacks are not requested.
- The game's heap mapped as GPU memory (`VK_EXT_map_memory_placed`) and reached by pointer from shaders. Without it shader memory reads returned
  zero (dark lighting) and vertex data was copied every frame.
- 4:3: render targets fill a taller screen, the view opens up (zoom 1.15: 87% of the 16:9 width, 16% more height; `LARECOMP_MPR_ZOOM`), the HUD
  stays in the 16:9 middle with the helmet frame stretched to the edges, the title / menu backdrop movie covers the screen.
- A new Vulkan surface after sleep or Home (the old one is lost; the picture stayed black).
- Log folder `LARECOMP_LOG_DIR`; `extracted/romfs.link` (the RomFS stays on the SD card).

## In Nebulos
- ROM: the user's XCI of version 1.0.0 (title 010012101468C000), with their own `prod.keys`.
- First launch (about 25 minutes from an SD card): hactool extracts `exefs` to internal storage and `romfs` (about 7 GB) to
  `<SD card>/Nebulos-gamedata/010012101468C000`. About 16 GB must be free on the card meanwhile.
- Saves: `_Nebulos/mpr-core/save`. The game's own saves only (no save states).
- Controls: buttons by position, as on a PC controller (the bottom button jumps, menus confirm with the printed A; Xbox button icons).
- Log: `Android/data/com.noryan.nebulos/files/mpr-log/primerecomp.log`. `files/runtime-env-mpr.txt` (KEY=VALUE lines) sets runtime test variables.

## Build
Needs `../../primerecomp-src` and the Switch runtime's dependencies (`../../smorecomp-src/android/deps`, see core-smo). Built with core-smo's CMake
(NDK 30).

## Tested (Retroid Pocket Nova, 2026-11-29)
First launch, title screen, menus, a new game through the opening into first-person play (about 60 fps; 41 to 58 fps moments in the opening scene
before the memory fix), moving, shooting, map, pause screen, the game's save loading, the Nebulos menu, sleep / wake, Home and back, close.
Not checked: anything past the first area's start, saving at a save station, sound by ear, rumble, gyro, the morph ball and visors, the game's
own options screens, PrimeRecomp's own menu (both sticks pressed).

## Known limits
- Map and pause screens: a visible edge near the top and bottom where the 16:9 backdrop ends.
- Pre-rendered movies shown during play keep 16:9.

