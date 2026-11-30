# core-corruption: Metroid Prime 3: Corruption (Wii, USA `RM3E01` revision 0)

[metroprime3staticrecomp](https://github.com/bonllavier/metroprime3staticrecomp) 0.1.8 (commit 2a57280, GPL-3.0, built on WiiCompiled and Aurora), a static
recompilation: NOT an emulator. The upstream builds for Windows and Linux; Android is ours (work in `../../mp3-src/recomp`, local branch `nebulos-local`,
never pushed). **The built library holds the game's translated code: personal use only, never publish; leave `corruption` out of public releases.**

## Build (this Mac)
1. Inputs from the user's disc (once): `../../mp3-src/host-bin/nod_extract_build_inputs <disc.rvz> ../../mp3-src/disc-extraction "RSO/Rev2 Production/"`,
   then `translate-recursive` (see the upstream `DEVELOPING.md` section 5; .NET 8 from `../../otherm-src/toolchain/dotnet`).
2. `../../mp3-research/prepare.sh`: the 74 game modules, switch repairs, runtime hooks, data blobs (ELF, `MKW_TARGET_OS=android`) and build shards.
3. `../../mp3-research/build_android.sh`: nod for Android, CMake (NDK 29), the library `build-android/libmp3_main.so` (about 14,000 compile steps).
4. `../../mp3-research/package.sh`: the stripped library, SDL's renamed Java is already in `../../mp3-src/nebulos-java`, data files and `Config.default.toml`.
5. `./gradlew :app:assembleRelease`.

## Android changes (all in `../../mp3-src`)
- Platform and processor flags for Android in the runtime's CMake; the product is a shared library with `SDL_main`.
- `sdl-nebulos/`: Aurora's patched SDL 3.4.4 with the Java package renamed `dev.corruption.sdl`; `SDLSurface` tells Aurora when the surface is ready.
- The program folder is `MP3_BASE_DIR` (`Android/data/com.noryan.nebulos/files/corruption`; logs in `UserData/Logs`); small bionic and x86-only fixes; one virtual gamepad (`platform/android/nebulos_vpad.c`).
- The translator writes ELF data blobs on a Mac; the hook script accepts the Mac's line endings.

## On the device
- Disc read in place from `_ROMS` (RVZ or ISO). Settings `UserData/Config.toml` there (made from `Config.default.toml` on the first start:
  4:3 (`widescreen = false`), gamepad, the PC's extra effects off). Saves (the Wii save memory) `_Nebulos/corruption-core/save`.

- Controls (the port's gamepad layout): R2 = Wii A (fire, confirm), A (bottom) = Wii B (jump, back), L2 = Z (lock on), right stick = look / pointer,
  Start = +. The Back button opens the Nebulos menu.
- A new game asks for a Mii: `RFL_DB.dat` (one default Mii, made by the project's `prepare_prime_mii_profile.py` from the disc's program) is added to a save
  memory that has none.
- Shaders: no pre-made recipe list and `ubershader = false`; with both on, the first start compiled over 13,000 at once and the Nova ran out of memory.
  Shaders are now built as the game meets them (something may appear a moment late the first time).
- `launch.sh` in `mp3-research` starts the game on the Nova and logs memory; logs are in `Android/data/.../files/corruption/UserData/Logs`.

## Status (2026-11-30, Nova)
Listed under RECOMPILED, disc read from the SD card; opening screens, title, game select, Mii choice, difficulty, opening scenes and the first playable view
in Samus's ship; 4:3; looking around with the right stick; about 60 fps in short samples there; 0.7-1.4 GB of memory; the game wrote `save.bin`; Nebulos Back
menu and Close Game work. Test saves were removed afterwards.
Known: Mii faces have no eyes or mouth, and one showed static (face textures not drawn).
Not verified: anything past the first view, saving at a station and loading it, sound by ear, the Wii Remote gestures, the port's F1 settings menu
(no keyboard), a second long session (the shader cache grows and is rebuilt at start), sleep.
