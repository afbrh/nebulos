plugins {
    id("com.android.library")
}

// :core-longshot (Switch 2, Ocarina of Time). Longshot (GPL-3.0), a static recompilation, as a one-game core. The libraries hold the game's
// translated code: PERSONAL USE ONLY, never published. Source in ../../longshot-src (branch android); builds and libraries in
// ../../longshot-android (see README-longshot.md).
val android_ = file("../../longshot-android")

android {
    namespace = "dev.longshot.core"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets {
        getByName("main") {
            java.srcDirs("src/main/java", android_.resolve("java"))
            jniLibs.srcDirs(android_.resolve("jniLibs"))
            assets.srcDirs(android_.resolve("assets"))
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
}
