plugins {
    id("com.android.library")
}

// :core-corruption (Wii, Metroid Prime 3: Corruption, RM3E01 revision 0). A static recompilation (metroprime3staticrecomp, GPL-3.0, built on WiiCompiled +
// Aurora) as a one-game core. The library holds the game's translated code: PERSONAL USE ONLY, never published. Sources in ../../mp3-src; the native library,
// its data files and SDL's renamed Java glue are put in place by ../../mp3-research/package.sh. See README-corruption.md.
val port = file("../../mp3-src")

android {
    namespace = "dev.corruption.core"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets {
        getByName("main") {
            java.srcDirs("src/main/java", port.resolve("nebulos-java"))
            jniLibs.srcDirs(port.resolve("nebulos-jniLibs"))
            assets.srcDir(port.resolve("nebulos-assets"))
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
}
