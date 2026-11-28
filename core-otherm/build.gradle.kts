plugins {
    id("com.android.library")
}

// :core-otherm (Wii: Metroid: Other M, USA R3OE01 revision 1) as a native port: gminustwo/otherm-recomp (GPLv3) from ../../otherm-src (local branch `nebulos-local`, never
// pushed). The game's PowerPC code is statically recompiled to C++ and compiled into libotherm_main.so, so the APK HOLDS GAME CODE: personal use only, never in a public
// release. The library is built outside Gradle, first: otherm-src/tools/build-nebulos.sh (which also stages nebulos/jniLibs and nebulos/assets). SDL3's Java side is
// :recomp-common's (com.noryan.recompsdl). See README-otherm.md.
val port = file("../../otherm-src/nebulos")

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
    doFirst { require(port.resolve("jniLibs/arm64-v8a/libotherm_main.so").isFile) { "Build the game library first: otherm-src/tools/build-nebulos.sh" } }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
}
