plugins {
    id("com.android.library")
}

// :core-mfusion (Game Boy Advance: Metroid Fusion, US). The native port of the metroidret/mf decompilation (github.com/kalasyan/metroid-fs-recomp,
// MIT decompilation, GPL-3.0 port layer) from ../../mf-src (local branch `nebulos-local`, never pushed). No game data in the library: it is read from the
// user's own ROM when the game starts. SDL3 is linked statically (renamed Java package com.noryan.recompsdl, :recomp-common). See README-mfusion.md.
val port = file("../../mf-src")
val sdlStatic = file("../../botwrecomp-src/android/deps/out-static")           // recomp-common/build_sdl_static.sh
val vpad = file("../recomp-common/src/main/cpp/recomp_vpad.c")

android {
    namespace = "com.noryan.nebulos.core.mfusion"
    compileSdk = 37
    ndkVersion = "27.0.12077973"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                targets("main")      // libmfusion_main.so (NEBULOS_CORE)
                arguments += listOf(
                    "-DMF_HOST=sdl", "-DMF_REGION=us", "-DANDROID_STL=c++_static", "-DCMAKE_BUILD_TYPE=Release", "-DNEBULOS_CORE=mfusion",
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
