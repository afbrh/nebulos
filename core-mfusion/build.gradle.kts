plugins {
    id("com.android.library")
}

// :core-mfusion (Game Boy Advance: Metroid Fusion, US). The native port of the metroidret/mf decompilation (github.com/kalasyan/metroid-fs-recomp,
// MIT decompilation, GPL-3.0 port layer) from ../../mf-src (local branch `nebulos-local`, never pushed). The library is the game's decompiled code, so the APK does NOT carry it: the Mac
// builder compiles it (mac-builder/prep_extra.py, same CMake arguments as before) and copies it to the device (StagedGameLibrary). The game itself is read from the
// user's own ROM when the game starts. SDL3 is linked statically (renamed Java package com.noryan.recompsdl, :recomp-common). See README-mfusion.md.
val port = file("../../mf-src")
val sdlStatic = file("../../botwrecomp-src/android/deps/out-static")           // recomp-common/build_sdl_static.sh
val vpad = file("../recomp-common/src/main/cpp/recomp_vpad.c")

android {
    namespace = "com.noryan.nebulos.core.mfusion"
    compileSdk = 37
    ndkVersion = "27.0.12077973"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
}
