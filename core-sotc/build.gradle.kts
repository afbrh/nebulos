plugins {
    id("com.android.library")
}

// :core-sotc (PS2: Shadow of the Colossus, USA SCUS-97472). Celosia (github.com/HenryKun55/celosia, GPL-3.0): the game's MIPS code
// statically recompiled to C++ and run on a native runtime with an OpenGL ES 3.2 renderer. Built from ../celosia-src (local branch
// `nebulos-android`, never pushed: its origin is the upstream project) by core-sotc/native/build.sh. The game library libps2EntryRunner.so holds recompiled game code, so the APK does NOT carry it: the Mac builder
// compiles it from the player's disc and stages it onto the device (StagedGameLibrary); the APK only carries libsotc_loader.so (src/main/cpp), which
// NativeActivity loads and which opens the staged library.
android {
    namespace = "com.noryan.nebulos.core.sotc"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        consumerProguardFiles("consumer-rules.pro")
        externalNativeBuild { cmake { arguments += "-DCMAKE_BUILD_TYPE=Release" } }
        buildConfigField("String", "VERSION_NAME", "\"Celosia (SotC USA, nebulos)\"")
    }
    externalNativeBuild { cmake { path = file("src/main/cpp/CMakeLists.txt"); version = "3.31.6" } }
    buildFeatures { buildConfig = true }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}

dependencies {
    api(project(":nebulos-api"))
    implementation("androidx.core:core-ktx:1.13.1")
    testImplementation("junit:junit:4.13.2")
}
