# ww-src: The Wind Waker (USA) for Nebulos

This folder is the Nebulos fork of [yacineolivier-maker/WindWaker-PC](https://github.com/yacineolivier-maker/WindWaker-PC) (CC0), a native PC port of the
[zeldaret/tww](https://github.com/zeldaret/tww) decompilation (CC0) on [Aurora](https://github.com/encounter/aurora) (MIT; `extern/aurora`, with the patches from
`pc/patches/aurora` already applied). It was imported as a plain snapshot (no upstream history) and extended for:

- the USA disc (GZLE01): `-DWW_VERSION=GZLE01` (VERSION 2); `config/GZLE01/config.yml` has the extra asset extract entries;
- clang/macOS and Android (NDK) builds: compiler-strictness fixes, static-init order fixes, `JASTrack`/`JASTrackPort` UB fixes;
- Android: `wwpc` is a shared library (`libwwpc_main.so`) for the `core-tww` module; `build_android.sh` builds and strips it into `nebulos-jniLibs/`.

No game data is in this folder. You need your own disc image. The Mac build needs an uncompressed `.iso` and dtk's split of the disc
(`python3 configure.py --version GZLE01`, `ninja build/tools/dtk`, `build/tools/dtk dol split config/GZLE01/config.yml build/GZLE01`, then ninja the
`build/GZLE01/include/...` targets); the Android core reads the `.ciso`/`.iso` in place. Build output (`build/`, `nebulos-jniLibs/`, `orig/`) is git-ignored.
The Android build needs SDL3 built with Nebulos's Java package (`SDL_PREFIX`, default `../../botwrecomp-src/android/deps/out-static`).
