plugins {
    id("com.android.library")
}

// :core-oracles (Game Boy Color: The Legend of Zelda: Oracle of Ages and Oracle of Seasons). The engine of oracles-decomp (GPL-3.0,
// github.com/kirby-letsgo/oracles-decomp) from ../../oracles-src (local branch `nebulos-local`, never pushed), WITHOUT its rewritten game code: the device
// translates the player's own ROM to C (src/ondevice, by lists of addresses) and compiles it with TinyCC (liborabuild.so). No game code, graphics, sound or
// data in the app. SDL3 is linked statically (renamed Java package com.noryan.recompsdl, :recomp-common). See README-oracles.md.
val port = file("../../oracles-src")
val sdlStatic = file("../../botwrecomp-src/android/deps/out-static")           // recomp-common/build_sdl_static.sh
val vpad = file("../recomp-common/src/main/cpp/recomp_vpad.c")
val tcc = file("../../ph-src/third_party/tinycc")
val builderAssets = file("build/generated/oraclesAssets")

android {
    namespace = "com.noryan.nebulos.core.oracles"
    compileSdk = 37
    ndkVersion = "28.2.13676358"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                targets("main", "orabuild")     // liboracles_main.so (the engine), liborabuild.so (translator + TinyCC)
                arguments += listOf(
                    "-DANDROID_STL=c++_static", "-DCMAKE_BUILD_TYPE=Release",
                    "-DNEBULOS_SDL3_STATIC=${sdlStatic.absolutePath}", "-DNEBULOS_VPAD_SOURCE=${vpad.absolutePath}",
                    "-DNEBULOS_TCC_DIR=${tcc.absolutePath}",
                )
            }
        }
    }
    externalNativeBuild { cmake { path = port.resolve("CMakeLists.txt"); version = "3.31.6" } }
    sourceSets { getByName("main") { assets.srcDir(builderAssets) } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

// What the on-device builder needs, under assets/oraclesbuild/{include,plan}: the engine's headers the game's C includes, TinyCC's own headers with the two
// it lacks, and the address plans (one per game).
val packOraclesBuilder = tasks.register<Sync>("packOraclesBuilder") {
    into(builderAssets)
    into("oraclesbuild/include") {
        from(port.resolve("src")) { include("game/asm.h", "core/gb.h", "core/bus.h", "hw/apu.h", "hooks/hooks.h", "ondevice/module.h") }
    }
    into("oraclesbuild/include/system") {
        from(tcc.resolve("include"))
        from(port.resolve("src/ondevice/include"))
    }
    into("oraclesbuild/plan") { from(port.resolve("src/ondevice/plan")) { include("*.plan") } }
}
tasks.named("preBuild") { dependsOn(packOraclesBuilder) }

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
    testImplementation("junit:junit:4.13.2")
}
