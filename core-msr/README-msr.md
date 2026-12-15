# core-msr: Metroid: Samus Returns (3DS)

The [msr2ds](https://github.com/gminustwo/msr2ds) native port, part of Nebulos since 2026-11-29 (before that it was its own app,
`io.github.gminustwo.msrnative`). It keeps its own in-game menu and controls; Quit in that menu returns to Nebulos. There is no Nebulos Back menu.

## The port
- Source: `../../msr-src`, msr2ds 2.3.0 (commit 7efa466; `native/` GPL-3.0-or-later, `src/` and `tools/` GPL-2.0-or-later), local branch `nebulos-local`, never pushed.
- The program is built by this module (`libmsr_main.so` with SDL2 inside, Java package renamed; `libmsr_adrenotools.so` and its hooks). The Turnip
  driver is the one in `:recomp-common`.
- The game's code is **not** in the app. `msr-src/nebulos/build.sh <your US .cci>` recompiles it on the Mac
  (`run/user/msr/recomp-android/libmsr_aot.so`; run it once before the first Gradle build, it also makes the library copies), and
  `msr-src/nebulos/push.sh` puts it on the device. Only the US dump (`.code` SHA-256 `669090e6...`) works.

## Nebulos changes
- 4:3 from the start: in play a quarter more of the level above and below, HUD in the corners; title, files and cutscenes fill the screen with their
  sides cut off, the title logo drawn smaller. There is no other view: the menu has no 4:3, widescreen or 3DS mode rows, and
  old settings that asked for them are ignored. Turnip by default (the phone's driver managed about 25 FPS at 4x).
- Inside Nebulos (`MSR_NEBULOS`, `NEBULOS`): its folders are `msr/` inside Nebulos' own; the port's launcher, its web links and bug reports do nothing.
- Each start of the program gets a fresh process (`MsrRelaunchActivity`), marked as a new launch for the crash guard.

## On the device
- ROM: read where it is (`_ROMS`).
- `Android/data/com.noryan.nebulos/files/msr/user/`: `msr/recomp-android/` (the game's code), `msr/settings.ini`, `msr/game-path.txt`, `logs/`.
- Saves `_Nebulos/msr-core/saves`, quick save `_Nebulos/msr-core/states`.
- Select: the port's menu. Select+L1 quick save, Select+R1 quick load.
- Testing: `PWR_SAVE_DIR=<folder>` in `files/msr/user/env.txt` leaves the real saves alone (remove the file after).

## Tested on the Nova (2026-11-29)
Title, file select, a new game's story screens (about 59 FPS), the menu, quick save, Restart, Quit back to Nebulos. Not rechecked inside Nebulos:
gameplay past the story screens, quick load, sound by ear, sleep.

## Sharing
Personal use only: keep `msr` out of public releases (the library built from the game holds game code; the program is GPL, as a whole
GPL-3.0-or-later, so a shared build would need its source).

## Licence
The Java files adapted from msr2ds are GPL-3.0-or-later: see `NOTICE` and `LICENSE`.
