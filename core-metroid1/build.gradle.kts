plugins {
    id("com.android.library")
}

// :core-metroid1 (NES: The Legend of Zelda). LegendOfZeldaNESRecomp (mstan, PolyForm Noncommercial) from ../../metroid1-src (local branch `nebulos-local`, never
// pushed): the cartridge's code recompiled from the user's own ROM at build time, with SDL2 2.32.10 whose Java package is renamed to
// com.noryan.nebulos.core.metroid1.sdl. Run metroid1-src/nebulos/rename_sdl.sh and build_host.sh once before building. The library holds game code, so the APK does NOT carry it: the
// Mac builder makes libmetroid1_main.so from the player's ROM (metroid1-src/nebulos/build_android.sh from src/main/cpp/CMakeLists.txt) and copies it to the device
// (StagedGameLibrary). See README-metroid1.md.
val port = file("../../metroid1-src")

android {
    namespace = "com.noryan.nebulos.core.metroid1"
    compileSdk = 37
    ndkVersion = "28.2.13676358"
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
