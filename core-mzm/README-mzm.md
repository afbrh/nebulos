# core-mzm: Metroid: Zero Mission (Game Boy Advance)

Native port: [kalasyan/metroid-zm-recomp](https://github.com/kalasyan/metroid-zm-recomp) (commit b33c9df), the [metroidret/mzm](https://github.com/metroidret/mzm) decompilation compiled for the device
with a small hand-written GBA layer (decompilation MIT, port layer GPL-3.0). No emulator. US ROM only (SHA-1 `5de8536afe1f0078ee6fe1089f890e8c7aa0a6e8`), read in place from the ROM
list; nothing from the game's data is bundled, but the library is the game's decompiled code: **leave `mzm` out of public releases**.

## Build
- Source `../mzm-src`, local branch `nebulos-local`, never pushed. Gradle builds `libmzm_main.so` from its CMakeLists (`-DNEBULOS_CORE=mzm`) with
  recomp-common's static SDL3 and virtual pad. Dear ImGui is a local copy in `mzm-src/nebulos/deps/imgui` (1.92.7).
- Shared app code: `recomp-common/.../GbaPort{Activity,Session,Native}`.

## Nebulos changes (in the source tree)
- Under `NEBULOS`: the game's own folder (`files/mzm`, settings in `options.ini`), saves linked to `_Nebulos/mzm-core/saves`, pause and save
  states for the Nebulos menu, touch pad off, VSync on. The port's menu is translated from Spanish to English (Select+Start opens it).
- 4:3 view (`widescreen = 4:3`, the default): 240x180, 20 more rows of the room; HUD at the top. Below an area only a screen tall the backgrounds
  mirror (the map there is junk in some rooms). Title, menus, map and cutscenes keep 3:2 in the center, with thin bars.
- Save states are tied to the build: after rebuilding the library older ones are refused. The in-game saves are not affected.

## Testing
`cmake -B build-headless -DCMAKE_TOOLCHAIN_FILE=<ndk>/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DMZM_HOST=headless`,
push the binary and a ROM to `/data/local/tmp`, then `MZM_WARP=<area>:<room> ./mzm_headless --rom x.gba --height 180 --dump-every 150 --out frames --save t.sav`
loads rooms directly and writes pictures. Controller input on the Nova: sendevent on event7 (304 A, 315 Start, 314+315 port menu, D-pad hat 16/17).
