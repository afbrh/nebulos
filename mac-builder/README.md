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
