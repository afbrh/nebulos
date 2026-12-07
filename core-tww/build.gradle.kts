plugins {
    id("com.android.library")
}

// :core-tww (GameCube: The Legend of Zelda: The Wind Waker, USA GZLE01). The zeldaret/tww decompilation compiled natively with Aurora (WebGPU/Dawn) and SDL3, via the PC port
// yacineolivier-maker/WindWaker-PC (CC0, ../../ww-src branch nebulos-usa-mac). ONE library, libwwpc_main.so, built by ../../ww-src/build/android (see README in ww-src/nebulos-notes).
// No recompilation of the user's disc: the game's code is the decompilation. The disc image is read in place (nod reads .iso/.ciso/.rvz/...).
val jni = file("../../ww-src/nebulos-jniLibs")

android {
    namespace = "com.noryan.nebulos.core.tww"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets { getByName("main") { jniLibs.srcDirs(jni) } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
}
