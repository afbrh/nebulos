plugins {
    id("com.android.library")
}

// :core-tphd (Wii U, The Legend of Zelda: Twilight Princess HD). A static recompilation (AsadSi/twilight-princess-hd-recomp, MPL-2.0, a fork of
// ZeldaWWHDRecomp) as a one-game core. The library holds the game's translated code: PERSONAL USE ONLY, never published. Source in ../../tphd-src;
// libraries and SDL's renamed Java glue in ../../tphd-research (see README-tphd.md).
val research = file("../../tphd-research")

android {
    namespace = "dev.tphd.core"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets {
        getByName("main") {
            java.srcDirs("src/main/java", research.resolve("java"))
            jniLibs.srcDirs(research.resolve("jniLibs"))
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
}
