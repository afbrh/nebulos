# core-nsmbu: New Super Mario Bros. U Deluxe (Nintendo Switch, 32-bit), native port, 4:3

The game's own AArch32 code runs on the CPU in a 32-bit program of its own, with the kernel, services and graphics of the shared Switch runtime built for
armv7. Port sources: `../../nsmbud-research/trial32` (local git, never pushed; its README says how it works). Only the base game build it was made for runs.

## Build
    ../nsmbud-research/trial32/build.sh      # first: libnsmbu_game32.so and its shader compiler (needs ../smorecomp-src headers and its deps)
    ./gradlew :app:assembleRelease           # this module builds host.c (arm64) and packages both

The 32-bit program sits among the arm64 libraries under a library's name, so the installer unpacks it; it is started, never loaded.
No game code or data is in the APK.

## On the device
- Game files: `Android/data/com.noryan.nebulos/files/native-dumps/0100EA80032EA000` (exefs/, romfs.bin), made on the first launch from the user's XCI.
- Data root `files/nsmbu`: sysdata/ (Mii data archive from the imported firmware), mods43/ (4:3 layouts made on the device), cache/, settings.
- Saves: `_Nebulos/nsmbu-core/save`.
- Log: `Android/data/com.noryan.nebulos/files/nsmbu.log`. Test switches: `runtime-env-nsmbu.txt` there (T32_VIEW43=0 for 16:9, T32_CAMLOG=1...).

## Controls
As the other Switch cores: Nebulos' A, B, X and Y are the Switch's (on the Nova the button printed A is the game's A). Back opens the Nebulos menu (the game pauses). No save states, rumble, touch, second player or Miis.
