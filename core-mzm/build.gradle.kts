plugins {
    id("com.android.library")
}

// :core-mzm (Game Boy Advance: Metroid: Zero Mission, US). The native port of the metroidret/mzm decompilation (github.com/kalasyan/metroid-zm-recomp,
// MIT decompilation, GPL-3.0 port layer) from ../../mzm-src (local branch `nebulos-local`, never pushed). No game data in the library: it is read from the
// user's own ROM when the game starts. SDL3 is linked statically (renamed Java package com.noryan.recompsdl, :recomp-common). See README-mzm.md.
val port = file("../../mzm-src")
val sdlStatic = file("../../botwrecomp-src/android/deps/out-static")           // recomp-common/build_sdl_static.sh
val vpad = file("../recomp-common/src/main/cpp/recomp_vpad.c")

android {
    namespace = "com.noryan.nebulos.core.mzm"
    compileSdk = 37
    ndkVersion = "27.0.12077973"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                targets("main")      // libmzm_main.so (NEBULOS_CORE)
                arguments += listOf(
                    "-DMZM_HOST=sdl", "-DMZM_REGION=us", "-DANDROID_STL=c++_static", "-DCMAKE_BUILD_TYPE=Release", "-DNEBULOS_CORE=mzm",
                    "-DNEBULOS_SDL3_STATIC=${sdlStatic.absolutePath}", "-DNEBULOS_VPAD_SOURCE=${vpad.absolutePath}",
                    "-DFETCHCONTENT_SOURCE_DIR_IMGUI=${port.resolve("nebulos/deps/imgui").absolutePath}",
                )
            }
        }
    }
    externalNativeBuild { cmake { path = port.resolve("CMakeLists.txt"); version = "3.31.6" } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
}
