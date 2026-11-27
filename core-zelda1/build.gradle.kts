plugins {
    id("com.android.library")
}

// :core-zelda1 (NES: The Legend of Zelda). LegendOfZeldaNESRecomp (mstan, PolyForm Noncommercial) from ../../zelda1-src (local branch `nebulos-local`, never
// pushed): the cartridge's code recompiled from the user's own ROM at build time, with SDL2 2.32.10 whose Java package is renamed to
// com.noryan.nebulos.core.zelda1.sdl. Run zelda1-src/nebulos/rename_sdl.sh and build_host.sh once before building. The library holds game code: personal use
// only, leave this module out of a public release. See README-zelda1.md.
val port = file("../../zelda1-src")

android {
    namespace = "com.noryan.nebulos.core.zelda1"
    compileSdk = 37
    ndkVersion = "28.2.13676358"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild { cmake { targets("zelda1_main"); arguments += "-DCMAKE_BUILD_TYPE=Release" } }
    }
    externalNativeBuild { cmake { path = file("src/main/cpp/CMakeLists.txt"); version = "3.31.6" } }
    sourceSets {
        getByName("main") {
            java.srcDirs("src/main/java", port.resolve("nebulos/deps/SDL2/android-project/app/src/main/java"))
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
}
