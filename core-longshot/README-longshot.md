# core-longshot: The Legend of Zelda: Ocarina of Time (Switch 2)

[Longshot](https://git.magicbean.dev/MagicBeanDev/Longshot) (GPL-3.0), a static recompilation: NOT an emulator. Source `../../longshot-src`, local branch
`android` (the Mac port `mac-60fps` plus memory trimming and the Android port), never pushed. Android builds in `../../longshot-android`.
**The built libraries hold the game's translated code: personal use only, never publish; leave `longshot` out of public releases** (Longshot's own rule:
nothing built from the game is shared). The N64 Ocarina of Time stays with core-shipwright.

## Build (this Mac)
1. `../../longshot-android/lift.sh` (about 2 min; reads `exefs/`, a copy of the Mac game's kept `.longshot_exefs`).
2. `../../longshot-android/build.sh` (NDK 29, about 10 min when everything changed): `libls_main.so`, `liblongshot_vk.so`.
3. `../../longshot-android/glue/build.sh`: SDL 3.4.18 (`libSDL3ls.so`, Java renamed `dev.longshot.sdl`), `libls_glue.so`, adrenotools' hooks.
4. The graphics driver: `../../mesa-src` (26.3.1) with `../../longshot-android/turnip-host-import.patch`
   (`ninja -C build-android src/freedreno/vulkan/libvulkan_freedreno.so`, venv `../../mesa-venv`), stripped into `longshot-android/driver/`.
5. `../../longshot-android/package.sh`, then `./gradlew :app:assembleRelease`.

## What the Android port changes
- 256 GB guest window at 128 GB (Android's address space is 512 GB), arm64 fiber switching and crash contexts, Android surface from the
  renderer's own Vulkan library, library and game-folder lookup (`host/posix/win32_posix.c`, `host/hos_sdl.c`, `nx2/build.py` LONGSHOT_ANDROID).
- The renderer needs `VK_EXT_external_memory_host`: added to Turnip over KGSL's user-memory mapping.
- Memory switches set by the activity: `LONGSHOT_TRIM_TEX_KB=64`, `RX_VK_CAP_SPARE_MB=32`, `RX_VK_TARGET_POOL_MB=128`.

## On the device
- Data, prepared on the Mac and copied by `../../longshot-android/push_data.sh`: `Nebulos-gamedata/oot-switch2` on the card (image.bin, shader
  files, texts, game files over 128 KB), the ~143,000 smaller game files in `Android/data/com.noryan.nebulos/files/longshot-small/mods` on the
  internal storage (about 3.4 GB), read through Longshot's mod overlay (`HOS_MODS`). `image.bin` must come from the same translation as the library.
- Saves and settings `_Nebulos/longshot-core/user` (`longshot_options.ini` written on first start: 4:3 output, lightest preset); log `run.log` there.
- Test switches: `KEY=VALUE` lines in `Nebulos-gamedata/oot-switch2/env.txt`.
- Movies decode since 2026-12-10: FFmpeg with dav1d (static in libavcodec.so), built by `core-longshot/build_av1.sh` (works in `longshot-android/av1`, which holds the dav1d clone and output); the same libs are now in `totkdroid-src/android/deps/ffmpeg/lib` (originals in `lib.orig-noav1`) because every core shares one libavcodec.so and the APK took the old one first.

## Memory budget
The Nova gives one app about 8 GB (`../../memprobe`). The Mac used 8.4 GB with the trimming above.

## Status 2026-12-01: paused, does not reach gameplay
Works on the Nova: start-up, title screen at about 60 fps (4:3, upright), buttons, new game, story narration; app memory 2.4 GB at the title and
5.1 GB in the opening. Opening movies are black, and the second one never ends (no AV1 decoder). With `HOS_SKIP_OPENING=1` the game starts
loading Kokiri Forest and Android closes it for memory (lmkd) at about 8.3-8.8 GB: the game's own memory alone is about 5.6-6.1 GB there
(`LONGSHOT_MEMLOG=2` in env.txt logs it), before its textures are loaded. Counting 1.8 GB less free memory for the game (tried, then
discarded) only delayed it. Next ideas, none tried: page idle game memory out to swap ahead of need (MADV_PAGEOUT; it compresses about 4:1),
smaller shadow map, an AV1 decoder over MediaCodec.
