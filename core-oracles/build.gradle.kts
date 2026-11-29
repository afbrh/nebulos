plugins {
    id("com.android.library")
}

// :core-oracles (Game Boy Color: The Legend of Zelda: Oracle of Ages and Oracle of Seasons). oracles-decomp (GPL-3.0, github.com/kirby-letsgo/oracles-decomp:
// the two games rewritten natively in C from the community disassembly) from ../../oracles-src (local branch `nebulos-local`, never pushed). No ROM, graphics,
// sound or game data in the app: the port reads them from the player's own ROM. SDL3 is linked statically (renamed Java package com.noryan.recompsdl,
// :recomp-common). See README-oracles.md.
val port = file("../../oracles-src")
val sdlStatic = file("../../botwrecomp-src/android/deps/out-static")           // recomp-common/build_sdl_static.sh
val vpad = file("../recomp-common/src/main/cpp/recomp_vpad.c")

android {
    namespace = "com.noryan.nebulos.core.oracles"
    compileSdk = 37
    ndkVersion = "28.2.13676358"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                targets("main")     // liboracles_main.so
                arguments += listOf(
                    "-DANDROID_STL=c++_static", "-DCMAKE_BUILD_TYPE=Release",
                    "-DNEBULOS_SDL3_STATIC=${sdlStatic.absolutePath}", "-DNEBULOS_VPAD_SOURCE=${vpad.absolutePath}",
                )
            }
        }
    }
    externalNativeBuild { cmake { path = port.resolve("CMakeLists.txt"); version = "3.31.6" } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
    testImplementation("junit:junit:4.13.2")
}
