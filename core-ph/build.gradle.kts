plugins {
    id("com.android.library")
}

// :core-ph (Nintendo DS: The Legend of Zelda: Phantom Hourglass, USA or Europe). phantom-hourglass-recomp (GPL-3.0, github.com/dguillot-gh/phantom-hourglass-recomp:
// the ARM9 code recompiled to C, the rest of the DS from melonDS) from ../../ph-src (local branch `nebulos-local`, never pushed). No game code or data in the app:
// the game is built on the device from the player's own ROM with TinyCC (libphbuild.so). SDL3 is linked statically (renamed Java package com.noryan.recompsdl,
// :recomp-common). See README-ph.md.
val port = file("../../ph-src")
val sdlStatic = file("../../botwrecomp-src/android/deps/out-static")           // recomp-common/build_sdl_static.sh
val vpad = file("../recomp-common/src/main/cpp/recomp_vpad.c")
val builderAssets = file("build/generated/phAssets")

android {
    namespace = "com.noryan.nebulos.core.ph"
    compileSdk = 37
    ndkVersion = "28.2.13676358"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                targets("main", "phbuild")      // libph_main.so (the program), libphbuild.so (recompiler + TinyCC)
                arguments += listOf(
                    "-DANDROID_STL=c++_static", "-DCMAKE_BUILD_TYPE=Release", "-DPH_SHELL=ON", "-DFFCC_BUILD_TESTS=OFF",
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

// What the on-device builder needs, under assets/phbuild/{tcc/include,rt,config}: TinyCC's headers, the runtime header the game's C includes and the
// recompiler's configs (function addresses and names only).
val packPhBuilder = tasks.register<Sync>("packPhBuilder") {
    into(builderAssets)
    into("phbuild/tcc/include") {
        from(port.resolve("third_party/tinycc/include"))
        from(port.resolve("tools/ondevice")) { include("*.h") }
    }
    into("phbuild/rt") { from(port.resolve("runtime/include")) }
    into("phbuild/config") { from(port.resolve("frontend/config")) }
}
tasks.named("preBuild") { dependsOn(packPhBuilder) }

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
    testImplementation("junit:junit:4.13.2")
}
