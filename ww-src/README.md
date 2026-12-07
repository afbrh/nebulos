# Wind Waker PC — native PC port of The Wind Waker (GameCube, PAL)

*[Français plus bas](#français)*

An unofficial, native Windows port of *The Legend of Zelda: The Wind Waker* (GameCube, European
disc **GZLP01**), built from the community decompilation
[zeldaret/tww](https://github.com/zeldaret/tww) and rendered with
[Aurora](https://github.com/encounter/aurora) (the GameCube graphics API reimplemented on WebGPU /
Dawn, Direct3D 12 or Vulkan). There is no emulation: the game's C++ code is compiled for x86-64.

**This repository contains no game data.** You need your own legally dumped PAL disc
(`GZLP01`, Rev 0, uncompressed `.iso`). Do not open issues asking for game files.

> Not affiliated with or endorsed by Nintendo. The Legend of Zelda and The Wind Waker are trademarks
> of Nintendo.

## Status

The game is playable from start to (at least) the Forsaken Fortress / Tower of the Gods part of the
story, played through by a family on Windows 11 with an Xbox controller. Not every area has been
played by hand; an automated sweep loads every stage and room (~430 of 457 load cleanly; the rest
are test stages or warp artefacts). Expect bugs — reports are welcome.

What works:

- Full game logic, all actors (the ones still undecompiled upstream were decompiled for PC),
  cameras, cutscenes, menus, PAL languages (French, English, German, Spanish, Italian).
- Audio: a PC reimplementation of the GameCube DSP mixer, output through SDL3.
- Memory card saves in GameCube `.gci` format (compatible with Dolphin), automatic `.bak` backups.
- Xbox / SDL controllers (rumble), keyboard + mouse, gyro aiming, editable `controls.ini`.

PC enhancements (all optional, in the F1 in-game menu or the `.ini` files):

- Fullscreen (F11 / Alt+Enter, Escape leaves it), any resolution, render scale, MSAA, anisotropic
  filtering, FXAA + sharpening, VSync.
- 16:9 widescreen with the HUD at the screen edges; Xbox button icons in the HUD and in text.
- "HD look": bloom, color grading, ambient occlusion (GTAO), dynamic sun/moon shadows, depth of field
  and distance haze in the style of *Wind Waker HD*, sun rays, light halos, torch lighting, water
  reflections, shore foam, denser particles.
- Gameplay: Swift Sail, fast text, autosave at doors, snapshots (save anywhere, F2 / Select),
  skippable opening, inverted camera axes.

Known limitations: no 60 fps yet (the game runs at its original 30 fps), PAL disc only.

## Building (Windows)

Requirements: Visual Studio 2022 or newer with the C++ desktop workload, CMake 3.25+, Ninja,
Python 3, Git. Dependencies (Aurora, Dawn, SDL3…) are fetched by CMake.

```
git clone --recursive https://github.com/yacineolivier-maker/WindWaker-PC
cd WindWaker-PC
rem from an "x64 Native Tools Command Prompt for VS":
cmake -S . -B build/pc -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build/pc --target wwpc
build\pc\wwpc.exe "path\to\The Wind Waker (GZLP01).iso"
```

Options: `--fullscreen`, `--dvd=<iso>`. Settings, logs and saves live in
`%APPDATA%\The Wind Waker` (`display.ini`, `controls.ini`, `gameplay.ini`).

The original decompilation still builds and matches the GameCube binaries byte for byte
(`python configure.py --version GZLP01 && python -m ninja`, see
[docs/README_decomp.md](docs/README_decomp.md)); every PC change is guarded by `#if TARGET_PC`.

Layout: `src/`, `include/` — the game (decompilation + PC changes); `pc/` — the PC platform layer
(audio, input, display, HD effects, settings menu); `pc/patches/aurora/` — local Aurora fixes;
`libs/dolphin/` — GameCube SDK headers used by the GameCube build.

## How it was made

This port was developed with heavy use of an AI coding assistant (Claude Code), steered and
play-tested by a human. Decompiled functions that were missing upstream were reconstructed for PC
and are **not** verified to match the original; they live only in this fork. Per zeldaret's
policy, nothing here is submitted upstream — please don't open PRs to zeldaret/tww with this code.

## Credits

- [zeldaret/tww](https://github.com/zeldaret/tww) contributors — the decompilation (CC0).
- [Aurora](https://github.com/encounter/aurora) by Luke Street and contributors (MIT).
- [Dusklight](https://github.com/TwilitRealm/dusklight) (Twilight Princess PC port) — conventions and the
  ambient occlusion mod this port's AO is based on.
- [SwitchWaker](https://github.com/centollOS/SwitchWaker) (MIT) — several bug fixes were adapted from
  its documented bug list (credited in the commits).
- Effect shaders: see `pc/src/gfx/licenses/` (XeGTAO, Bevy, Spartan — MIT / Apache-2.0).

License: see [LICENSE](LICENSE) (CC0, as the decompilation) and the third-party licenses above.

---

## Français

Portage PC natif et non officiel de *The Legend of Zelda: The Wind Waker* (GameCube, disque européen
**GZLP01**), construit à partir de la décompilation communautaire
[zeldaret/tww](https://github.com/zeldaret/tww) et affiché avec
[Aurora](https://github.com/encounter/aurora) (WebGPU : Direct3D 12 ou Vulkan). Aucune émulation :
le code C++ du jeu est compilé pour PC.

**Ce dépôt ne contient aucune donnée du jeu.** Il faut votre propre copie du disque PAL
(`GZLP01`, `.iso` non compressé).

**État :** jouable du début jusqu'au moins la Forteresse Maudite / la Tour des Dieux, testé en
famille sur Windows 11 avec une manette Xbox. Son, sauvegardes (format `.gci` compatible Dolphin),
manette, clavier + souris, et de nombreuses améliorations optionnelles (menu F1) : plein écran,
écran large 16:9, anticrénelage, « look HD » (bloom, ombres dynamiques, occlusion ambiante,
profondeur de champ, reflets), voile rapide, texte rapide, sauvegardes automatiques et instantanées.
Pas encore de 60 images/s. Des bugs restent possibles : les signalements sont bienvenus.

**Compilation :** voir la section *Building* ci-dessus (Visual Studio, CMake, Ninja, Python).

**Fabrication :** développé en grande partie avec un assistant de programmation IA (Claude Code),
dirigé et testé par un humain. Rien n'est proposé au projet zeldaret/tww.

Ce projet n'est ni affilié ni approuvé par Nintendo.
