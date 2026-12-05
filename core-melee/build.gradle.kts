plugins {
    id("com.android.library")
}

// :core-melee (GameCube: Super Smash Bros. Melee NTSC 1.02, GALE01). Melee Unlocked's Source Port (github.com/hero88go/melee-unlocked, GPL-3.0) built for Android arm64 from
// ../../meleeunlocked-src (port/android: host + GLES renderer, NDK clang; the decompiled game itself is built with GCC and is NOT in the APK: the Accreator stages it, see
// StagedGameLibrary). The native libraries and SDL2's Java (package renamed org.meleesdl.app) are staged by stage.py. See README-melee.md.
android {
    namespace = "com.noryan.nebulos.core.melee"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets {
        getByName("main") {
            java.srcDirs("src/main/java", "staged/java")
            jniLibs.srcDirs("staged/jniLibs")
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

dependencies {
    api(project(":nebulos-api"))
    implementation("androidx.core:core-ktx:1.13.1")
}
