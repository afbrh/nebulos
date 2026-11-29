plugins {
    id("com.android.library")
}

// :core-otherm (Wii: Metroid: Other M, USA R3OE01 revision 1) as a native port: gminustwo/otherm-recomp (GPLv3) from ../../otherm-src (local branch `nebulos-local`, never
// pushed). The APK holds NO game code: the device translates the player's own disc and compiles it on the first launch (OthermBuild). What the app ships
// is made outside Gradle, first: otherm-src/tools/ondevice/ (build-llvm.sh, build-translator.sh, configure-engine.sh, then make_kit.py, which writes
// nebulos/ondevice/). SDL3's Java side is :recomp-common's (com.noryan.recompsdl). See README-otherm.md.
val port = file("../../otherm-src/nebulos/ondevice")

android {
    namespace = "com.noryan.nebulos.core.otherm"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets {
        getByName("main") {
            jniLibs.srcDirs(port.resolve("jniLibs"))
            assets.srcDir(port.resolve("assets"))
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

tasks.matching { it.name == "preBuild" }.configureEach {
    doFirst { require(port.resolve("assets/otherm_kit.zip").isFile) { "Make the on-device kit first: otherm-src/tools/ondevice/make_kit.py" }
        require(!port.resolve("jniLibs/arm64-v8a/libotherm_main.so").isFile) { "The app must not ship the game library" } }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
}
