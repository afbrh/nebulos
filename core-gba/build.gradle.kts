plugins {
    id("com.android.library")
    id("org.jetbrains.kotlin.plugin.compose")
}

// :core-gba — every Game Boy, Game Boy Color and Game Boy Advance game on ONE core: mGBA (MPL-2.0) from ../../mgba-src (a plain clone of
// github.com/mgba-emu/mgba), behind the small C interface in ../gbacore (the iOS app uses the same one). The game file is read at run time:
// no game code in the app, nothing to stage. The picture is drawn by the shared Compose EmulatorScreen (whole-number scale, LCD grid).
android {
    namespace = "com.noryan.nebulos.core.gba"
    compileSdk = 37
    ndkVersion = "30.0.16248370"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild { cmake { arguments += listOf("-DANDROID_STL=none") } }
    }
    externalNativeBuild { cmake { path = file("src/main/cpp/CMakeLists.txt") } }
    buildFeatures { compose = true }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":shared"))
    implementation("androidx.core:core-ktx:1.13.1")
    implementation("androidx.activity:activity-compose:1.9.2")
    implementation(platform("androidx.compose:compose-bom:2024.09.02"))
    implementation("androidx.compose.ui:ui")
    implementation("androidx.compose.foundation:foundation")
    implementation("androidx.compose.material3:material3")
}
