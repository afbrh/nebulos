plugins {
    id("com.android.library")
}

// :core-gb (Game Boy / Game Boy Color: Pokemon Red, Blue, Yellow, Gold, Silver, Crystal; Super Mario Land 1 and 2; Link's Awakening DX). gb-recompiled
// (arcanite24/gb-recompiled, MIT) from ../../gbrecomp-src (local branch `nebulos-local`, never pushed): each game's machine code is translated to C by
// gbrecomp from the player's own ROM and compiled with its runtime and SDL2 2.32.10 (Java package renamed to com.noryan.nebulos.core.gb.sdl by
// gbrecomp-src/nebulos/rename_sdl.sh; run it once) into ONE library per game: libgbgame.so. That library holds game code (and the ROM), so the APK does NOT
// carry it: the Mac builder (Accreator) makes it (gbrecomp-src/nebulos/android/CMakeLists.txt) and copies it to the device (StagedGameLibrary, one staged
// folder per game: gb-<slug>). The module itself has only Java/Kotlin. See README-gb.md.
val port = file("../../gbrecomp-src")

android {
    namespace = "com.noryan.nebulos.core.gb"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets {
        getByName("main") {
            java.srcDirs("src/main/java", port.resolve("nebulos/deps/SDL2/android-project/app/src/main/java"))
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
}
