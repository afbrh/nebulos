# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project goal

A PC port of The Legend of Zelda: The Wind Waker. This repo started as a clone of the
[zeldaret/tww](https://github.com/zeldaret/tww) matching decompilation. Right now it rebuilds the
original GameCube PowerPC binaries byte for byte. The port means getting this C/C++ source
to compile for x86-64 and swapping out the GameCube hardware/SDK layer for PC backends.

The target version is **GZLP01 (PAL, Rev 0)**, because that's the disc the user owns. The ISO is at
`orig/GZLP01/GZLP01.iso` (a hard link to the ISO in the sibling `Rom\` folder). `orig/*/*`, build outputs, `*.dol`, `*.rel`
and extracted assets are gitignored. Never commit game data.

Folder layout: this repo is the `Developpement\` folder of the local project directory. Next to it are `Jeu\` (the installed
game the user plays, desktop shortcut; `pc\tools\install_shortcut.ps1` installs there), `Rom\` (the ISO),
`References\` (dusklight, aurora reference repos) and `Outils_Claude\` (local test/build helper scripts,
not in git).

Upstream does not accept AI-generated contributions. Keep port work in this fork and do not open
PRs to zeldaret/tww.

## Commands (Windows, native tooling)

```
python configure.py --version GZLP01      # generates build.ninja + objdiff.json (re-run after editing configure.py)
python -m ninja                           # build; ninja comes from pip (--user), not on PATH as `ninja`
python configure.py --version GZLP01 --non-matching   # build equivalent/modded objects (needed once code diverges)
python configure.py --version GZLP01 --debug          # debug info, non-matching
```

A build checks its output hashes against `config/GZLP01/` and prints a progress report. Outputs go to
`build/GZLP01/`: `main.dol` plus one directory per REL module, e.g. `build/GZLP01/d_a_am/`.
To diff a single object, use objdiff (GUI or `objdiff-cli`) with the generated `objdiff.json`. There
is no unit-test suite. The "test" is whether the objects match.

Decomp tooling that gets downloaded automatically into `build/tools` and `build/compilers`: decomp-toolkit (dtk), objdiff,
the MWCC (Metrowerks CodeWarrior) compilers run through wibo/sjiswrap, and binutils.

## How the build is defined

- `configure.py` is the single source of truth for which source files exist, which compiler and flags each
  library uses, and whether each object is `Matching`/`NonMatching`/`MatchingFor(versions...)`/
  `Equivalent`. Objects that aren't marked matching are linked from the original
  assembly that dtk extracted from the ISO. As of the initial build (2026-10-08), about 78% of code
  matches and about 66% is linked from C++ source.
- `config/<VERSION>/` holds `config.yml`, `splits.txt` (which address ranges go to which .cpp) and `symbols.txt`
  for the DOL. Each REL has its own copy of these under `config/<VERSION>/rels/<module>/`. `build.sha1` holds the expected hashes.
- `tools/project.py` is the shared decomp build generator. `configure.py` only declares data.

## Source architecture (src/ and include/ mirror each other)

The layers, from hardware up:

- `dolphin/`: the Nintendo GameCube SDK (OS, GX graphics, DVD, PAD, AI/AX audio, VI, CARD, EXI).
  **This is the main thing the port replaces**: GX → a modern graphics API, DVD → host
  filesystem/disc reader, PAD → SDL-style input, and so on.
- `PowerPC_EABI_Support/`, `TRK_MINNOW_DOLPHIN/`, `OdemuExi2/`, `amcstubs/`, `odenotstub/`: the Metrowerks
  runtime/MSL and debugger stubs. These are PowerPC-specific and get replaced by the host CRT on PC.
- `JSystem/`: Nintendo's engine library. `JKernel` covers heaps, archives and the filesystem. `J3DGraph*` is the
  3D model/animation pipeline built directly on GX. `J2DGraph` is 2D/UI. `JAudio` is the sequenced audio
  engine. `JParticle`, `JStudio` (cutscenes), `JMessage`, `JUtility`.
- `SSystem/`: small utility/math layer (`SComponent`).
- `m_Do/`: the "machine Do" platform glue. It has `main`, the graphics frame loop, DVD/archive loading,
  controller and audio init, memory card, and the reset logic. This is the natural seam for PC-specific
  entry and initialization code.
- `f_pc/`: the process framework, a generic tree/priority/queue scheduler for every game
  object. `f_op/` sits on top of it and adds actors, scenes, overlaps, cameras, messages and their
  managers. `f_ap/` is the top-level game loop.
- `d/`: the game itself. `d/actor/d_a_*.cpp` are the individual actors. **Most actors ship
  as separate REL modules** (relocatable DLL-like overlays) that are loaded at runtime through
  `DynamicLink.cpp` / `REL/executor.c`. A PC port will most likely link them statically and swap the
  dynamic loader for a static profile table.
- `JAZelAudio/`: the Zelda-specific audio layer on top of JAudio.
- `c/`: misc game helpers.

Porting concerns that cut across the codebase: the source assumes big-endian data (every asset
is big-endian), 32-bit pointers (structures are hand-matched to the original layouts, and a lot of
code relies on `sizeof`/offsets), MWCC-specific extensions/pragmas and inline asm (`asm {}`
blocks, paired-single math in `JMath`/`dolphin/mtx`), and fixed-function GX display lists.

## Docs to consult

- `docs/decompiling.md`: the decomp workflow, and `docs/coding_guidelines.md`: naming and style conventions.
- `docs/regalloc.md`: matching tricks (only relevant to keeping code matching).
- The Twilight Princess decomp (zeldaret/tp) shares a large part of JSystem/f_pc/f_op/m_Do with this game.
