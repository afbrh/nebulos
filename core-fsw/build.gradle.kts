plugins {
    id("com.android.library")
}

// :core-fsw (Game Boy Advance: The Legend of Zelda: Four Swords, US). Pedestal (Jyhsus, PolyForm Noncommercial) on mstan's GBARecomp, ../../pedestal-src (local, never published): the game recompiled from the player's own ROM, so the library is built on the Mac (mac-builder/prep_extra.py) and copied to the device (StagedGameLibrary); the APK does not carry it. Two virtual GBAs on one emulated cable show the Link you control; L/R swaps. See README-fsw.md.
val port = file("../../pedestal-src")
val sdlStatic = file("../../botwrecomp-src/android/deps/out-static")           // recomp-common/build_sdl_static.sh
val vpad = file("../recomp-common/src/main/cpp/recomp_vpad.c")

android {
    namespace = "com.noryan.nebulos.core.fsw"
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
