# core-mfusion: Metroid Fusion (Game Boy Advance)

Native port: [kalasyan/metroid-fs-recomp](https://github.com/kalasyan/metroid-fs-recomp) (commit 62c52f4), the [metroidret/mf](https://github.com/metroidret/mf) decompilation compiled for the device
with a small hand-written GBA layer (decompilation MIT, port layer GPL-3.0). No emulator. US ROM only (SHA-1 `ca33f4348c2c05dd330d37b97e2c5a69531dfe87`), read in place from the ROM
list; nothing from the game's data is bundled, but the library is the game's decompiled code: **leave `mfusion` out of public releases**.

## Build
- Source `../mf-src`, local branch `nebulos-local`, never pushed. Gradle builds `libmfusion_main.so` from its CMakeLists (`-DNEBULOS_CORE=mfusion`) with
  recomp-common's static SDL3 and virtual pad. Dear ImGui is a local copy in `mf-src/nebulos/deps/imgui` (1.92.7).
- Shared app code: `recomp-common/.../GbaPort{Activity,Session,Native}`.

## Nebulos changes (in the source tree)
- Under `NEBULOS`: the game's own folder (`files/mfusion`, settings in `options.ini`), saves linked to `_Nebulos/mfusion-core/saves`, pause and save
  states for the Nebulos menu, touch pad off, VSync on. The port's menu is translated from Spanish to English (Select+Start opens it).
- 4:3 view (`widescreen = 4:3`, the default): 240x180, 20 more rows of the room; HUD at the top. Below an area only a screen tall the backgrounds
  mirror (the map there is junk in some rooms). Title, menus, map and cutscenes keep 3:2 in the center, with thin bars.
- Save states are tied to the build: after rebuilding the library older ones are refused. The in-game saves are not affected.

## Testing
`cmake -B build-headless -DCMAKE_TOOLCHAIN_FILE=<ndk>/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DMF_HOST=headless`,
push the binary and a ROM to `/data/local/tmp`, then `MF_WARP=<area>:<room> ./mf_headless --rom x.gba --height 180 --dump-every 150 --out frames --save t.sav`
loads rooms directly and writes pictures. Controller input on the Nova: sendevent on event7 (304 A, 315 Start, 314+315 port menu, D-pad hat 16/17).
