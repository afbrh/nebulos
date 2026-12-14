# Nebulos Mac builder (trial, 2026-12-01)

Prepares games on a Mac from the user's own files and puts them on the device, so no ROMs folder is needed there.
Plan: `../../nebulos-mac-builder-plan.md`. Trial games: Super Mario Odyssey, Twilight Princess HD, The Minish Cap.
The trial installs a **second app** (`com.noryan.nebulos.trial`, "Nebulos Trial") with its own folders and saves.

**What it makes holds the user's own game files and code made from them: never share it.**

## Run
Needs `../../hactool-src` (built), `../../tphd-src`, `../../tphd-research` (the library made from the game), the Android SDK and a JDK.

    ./build_extractors.sh
    ./nebulos_builder.py prepare --roms <ROMs folder> --keys <your prod.keys>
    (in the nebulos folder) ./gradlew :app:assembleRelease -Pnebulos.trial -Pnebulos.base -Pnebulos.cores=smo,tphd,tmc
    ./nebulos_builder.py apk --base <that APK>
    ./nebulos_builder.py --serial <device> install
    ./nebulos_builder.py --serial <device> push
    ./nebulos_builder.py --serial <device> compare com.noryan.nebulos     # optional: against files the device made itself

Output goes to `../../nebulos-mac-builder-work` (set `NEBULOS_BUILDER_WORK` to change). `keys/` there holds this Mac's
signing key: lose it and the next app cannot be installed over the old one.

## Accreator: collection packages (2026-12-13)
The app shows one card per collection (Zelda, Metroid; the list is `COLLECTIONS` in `packages.py`). On launch it builds every game of every
collection that is not built yet (`sync.py build`) and keeps the result in `<work>/packages/<game>/`. "Send to Nova"
(`sync.py sync --packages zelda,metroid`) copies the ticked collections and takes every other game off the device (saves stay).

- Builders added for packages: Minish Cap, Oracle of Ages / Seasons, Zelda II, Phantom Hourglass, Spirit Tracks. Each core takes the Mac's library
  (`staged/<core>`, `ENGINE_ID` in its Files class) and still builds on the device when there is none.
- Wind Waker HD: built from `../../wwhd-mac-src` (restored 2026-12-13 from the private source backup) with the dependency copies in
  `smg-nebula-deps`; the app loads it from `staged/wwhd` in place of its on-device translator. Spirit Tracks needs a USA 1.0 or European dump (USA 1.1 is left out).
- Test hooks: `ACCREATOR_NO_AUTOBUILD=1`, `ACCREATOR_SNAPSHOT=<file.png>` (writes the window there and quits).

## How the app takes part
- `app/.../data/PreparedLibrary.kt`: a `nebulos-library.json` in the app's external folder replaces the ROM scan.
- `-Pnebulos.trial`: separate app id, name "Nebulos Trial", not offered as a home screen.
- `-Pnebulos.base`: leaves out libraries made from the user's game (so far `libtphd_main.so`); the `apk` step adds them
  to the finished app, aligns it and signs it with this Mac's key.

## Trial results (2026-12-01, on the Nova)
See `../../nebulos-mac-builder-plan.md`, "Phase 1 results". All three games run in the trial app from what this tool made.

## Notes
- The trial build asks for no All files access, so it cannot read the ROMs folder or the real saves.
- `adb push` cannot create folders in an app's external folder: `push` makes them first.
- `push` never closes a game that is open in the trial app.

## Subset builds and the GPU driver (found 2026-12-01)
A Switch core needs the Turnip graphics driver, which it loads through four hook libraries (`libmain_hook.so`, `libhook_impl.so`,
`libgsl_alloc_hook.so`, `libfile_redirect_hook.so`) that the full app gets from other cores. An app built with only `-Pnebulos.cores=smo,...`
lacks them: the log says `driver ...: FAILED, using the system driver` and Odyssey's New Game opening renders black (Resume still looks
right). The base app a user downloads is the full one, so this only matters for test builds: keep the hook libraries in any subset.

## Trial limits
- Only three games; the other cores have no preparer yet.
- The base app still needs this Mac's source folders to be built (the plan's phase 4).
- The add step takes the game-code library already built under `tphd-research`; it does not translate the game itself yet.

## Clean install (2026-12-01, the whole flow on the Nova)
The old app was removed, the 30-game app installed, All files access switched on by the user, then (one game at a time: prepare, copy, delete the
Mac's copy) `jak-push`, `switch-prepare` + `switch-push` for the Switch games (`--internal-only` where the SD card part survived the reinstall and
`switch-compare` had shown it identical), `romcopy` for the games a core reads or converts itself (Super Metroid, Zelda, Super Mario Bros.,
Zero Mission, Fusion, Minish Cap, Majora's Mask, A Link to the Past, Super Mario World, Super Mario 64, Wind Waker HD, Echoes, Corruption, Samus
Returns, A Link Between Worlds), `gamecode-push` (the two 3DS libraries), then `library`. Copy time: about 17 minutes. All 29 games then started.
Switch 2 Ocarina is not in the list (its internal data went with the app).
