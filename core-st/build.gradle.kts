plugins {
    id("com.android.library")
}

// :core-st (Nintendo DS: The Legend of Zelda: Spirit Tracks, USA 1.0 or Europe). spirit-tracks-recomp (GPL-3.0, github.com/dguillot-gh/spirit-tracks-recomp:
// the ARM9 code recompiled to C, the rest of the DS from melonDS) from ../../st-src (local branch `nebulos-local`, never pushed). No game code or data in the app:
// the game is built on the device from the player's own ROM with TinyCC (libstbuild.so). SDL3 is linked statically (renamed Java package com.noryan.recompsdl,
// :recomp-common). See README-st.md.
val port = file("../../st-src")
val sdlStatic = file("../../botwrecomp-src/android/deps/out-static")           // recomp-common/build_sdl_static.sh
val vpad = file("../recomp-common/src/main/cpp/recomp_vpad.c")
val builderAssets = file("build/generated/stAssets")

android {
    namespace = "com.noryan.nebulos.core.st"
    compileSdk = 37
    ndkVersion = "28.2.13676358"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                targets("main", "stbuild")      // libst_main.so (the program), libstbuild.so (recompiler + TinyCC)
                arguments += listOf(
                    "-DANDROID_STL=c++_static", "-DCMAKE_BUILD_TYPE=Release", "-DST_SHELL=ON", "-DFFCC_BUILD_TESTS=OFF",
                    "-DNEBULOS_SDL3_STATIC=${sdlStatic.absolutePath}", "-DNEBULOS_VPAD_SOURCE=${vpad.absolutePath}",
                )
            }
        }
    }
    externalNativeBuild { cmake { path = port.resolve("CMakeLists.txt"); version = "3.31.6" } }
    sourceSets { getByName("main") { assets.srcDir(builderAssets) } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

// What the on-device builder needs, under assets/stbuild/{tcc/include,rt,configs}: TinyCC's headers, the runtime header the game's C includes and the
// recompiler's configs, one folder per release (function addresses and names only).
val packStBuilder = tasks.register<Sync>("packStBuilder") {
    into(builderAssets)
    into("stbuild/tcc/include") {
        from(port.resolve("third_party/tinycc/include"))
        from(port.resolve("tools/ondevice")) { include("*.h") }
    }
    into("stbuild/rt") { from(port.resolve("runtime/include")) }
    into("stbuild/configs") { from(port.resolve("frontend/config")) }
}
tasks.named("preBuild") { dependsOn(packStBuilder) }

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
    testImplementation("junit:junit:4.13.2")
}
