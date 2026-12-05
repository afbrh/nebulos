plugins {
    id("com.android.library")
}

// :core-gow (PS2: God of War, USA SCUS-97399). KIexster/god-of-war-recomp (GPL-3.0, on PS2Recomp + Waffle565's runtime): the game's MIPS code
// statically recompiled to C++ and run on a native runtime whose GS renderer was ported to OpenGL ES 3.2. Built from ../gowport-work/PS2Recomp by core-gow/native/build.sh (never pushed). The game library libps2EntryRunner.so holds recompiled game code, so the APK does NOT carry it: the Mac builder
// compiles it from the player's disc and stages it onto the device (StagedGameLibrary); the APK only carries libgow_loader.so (src/main/cpp), which
// NativeActivity loads and which opens the staged library.
android {
    namespace = "com.noryan.nebulos.core.gow"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        consumerProguardFiles("consumer-rules.pro")
        externalNativeBuild { cmake { arguments += "-DCMAKE_BUILD_TYPE=Release" } }
        buildConfigField("String", "VERSION_NAME", "\"god-of-war-recomp (God of War USA, nebulos)\"")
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
