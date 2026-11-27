# core-msr: Metroid: Samus Returns (3DS)

A launcher for a separate app, `io.github.gminustwo.msrnative` ("Samus Returns"): the [msr2ds](https://github.com/gminustwo/msr2ds) native port.
Nebulos starts it straight into the game; Quit in the game's menu closes it.

## The port
- Source: `../msr-src`, msr2ds 2.3.0 (commit 7efa466, GPL-2.0), local branch `nebulos-local`, never pushed.
- Build: `../msr-src/nebulos/build.sh <your US .cci>`. It recompiles the game's code into `run/user/msr/recomp-android/libmsr_aot.so` (NDK 27's
  clang in place of the Zig the project downloads) and builds the APK from local copies of SDL 2.32.10, zstd and libpng. Only the US dump
  (`.code` SHA-256 `669090e6...`) works.
- The APK holds no game code (it does carry Mesa's Turnip driver); the recompiled library does: keep it to yourself.

## Nebulos changes
- 4:3 is on from the start. In play it shows a quarter more of the level above and below, with the HUD in the corners (the port's own mode). Out of
  play (title, files, cutscenes) the 5:3 picture now fills the screen with its sides cut off, and the title logo is drawn smaller to stay whole.
- Turnip (`assets/turnip.zip`, the Eden core's v26.2.0-R8) is installed with the app and used by default: the phone's driver managed about 25 FPS
  on the title screen at 4x, Turnip holds 60.
- A start with `--direct` applies the chosen driver, and the game's Quit then closes the app.
- Defaults: 4x internal resolution (960 rows, the Nova's height), 60 FPS.

## On the device
- Files in `/sdcard/Android/data/io.github.gminustwo.msrnative/files/user/`: the game (`MetroidSamusReturns.cci`), `msr/game-path.txt`,
  `msr/recomp-android/` (library and `module.json`). `../msr-src/nebulos/push.sh <your US .cci>` puts them there. Make folders with `adb shell mkdir`
  before the first start and do not `chmod` them, or adb cannot read the logs. Uninstalling the app deletes all of it, saves too.
- Saves: `user/native-save/savedata`. Logs: `user/logs`. Settings: `user/msr/settings.ini`.
- Select: the port's menu (resolution, HUD, controls, cheats, quick save and load). Select+LB quick save, Select+RB quick load.
- Testing: put `PWR_SAVE_DIR=user/test-save` in `user/env.txt` to leave the real saves alone (remove the file after).
