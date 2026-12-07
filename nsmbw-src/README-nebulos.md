# nsmbw-src: New Super Mario Bros. Wii (USA rev 2) for Nebulos

Snapshot (no upstream history) of the Nebulos fork of ral1009/NSMBWiicompiled (GPL-3, see `LICENSE`): a static recompilation of NSMBW on the WiiCompiled
runtime and the Aurora graphics layer (`aurora-main`), extended for macOS arm64 and Android (`core-nsmbw`).

No game data is here. `generated_nsmbw-E2/` (the translated game, made from your own disc by the translator) and the Nintendo system data
`runtime/assets/dsp/dsp_coef.bin` + `runtime/assets/wii/` are git-ignored: keep them locally. Build the Android library with `./build_android.sh`, then `./stage.sh`
(strips it into `nebulos-jniLibs/`, which `core-nsmbw` packs). `build_android.sh` expects the Android dependency checkouts it names (SDL3 built with
Nebulos's Java package, Dawn/abseil/etc. sources) next to this repo; adjust `SDLP`/`D` at its top.
