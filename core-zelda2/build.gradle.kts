plugins {
    id("com.android.library")
}

// :core-zelda2 (NES: Zelda II - The Adventure of Link, USA). NESRecomp's cycle runtime (PolyForm Noncommercial) from ../../zelda2-src (local branch
// `nebulos-local`, never pushed), WITHOUT any game code: on first launch the device recompiles the player's own ROM to C (the recompiler, by the address
// list made from the CC0 disassembly) and compiles it with TinyCC (libzelda2build.so). SDL2 is linked statically, its Java package renamed to
// com.noryan.nebulos.core.zelda2.sdl (zelda2-src/nebulos/rename_sdl.sh; run it once before building). See README-zelda2.md.
val port = file("../../zelda2-src")
val tcc = file("../../ph-src/third_party/tinycc")
val builderAssets = file("build/generated/zelda2Assets")

android {
    namespace = "com.noryan.nebulos.core.zelda2"
    compileSdk = 37
    ndkVersion = "28.2.13676358"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                targets("zelda2_main", "zelda2build")     // the engine; the recompiler + TinyCC
                arguments += listOf("-DCMAKE_BUILD_TYPE=Release", "-DNEBULOS_TCC_DIR=${tcc.absolutePath}")
            }
        }
    }
    externalNativeBuild { cmake { path = file("src/main/cpp/CMakeLists.txt"); version = "3.31.6" } }
    sourceSets {
        getByName("main") {
            java.srcDirs("src/main/java", port.resolve("nebulos/deps/SDL2/android-project/app/src/main/java"))
            assets.srcDir(builderAssets)
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

// What the on-device builder needs (assets/zelda2build): the headers the game's C includes (flat), TinyCC's own headers, the program table, the
// recompiler's settings and the address list. Addresses and engine headers only, nothing from the game.
val packZelda2Builder = tasks.register<Sync>("packZelda2Builder") {
    into(builderAssets)
    into("zelda2build/include") {
        from(port.resolve("nesrecomp/runner/cyc")) { include("cyc_recomp.h", "cpu6502.h", "cyc_hooks.h", "cyc_trace.h", "hw.h", "cyc_headroom.h") }
        from(port.resolve("nebulos/include"))
        from(tcc.resolve("include")) { exclude("stdint.h", "stdio.h", "setjmp.h") }
    }
    into("zelda2build") {
        from(port.resolve("nebulos")) { include("program_table.c") }
        from(port.resolve("config")) { include("game.toml", "cyc_seeds.txt") }
    }
}
tasks.named("preBuild") { dependsOn(packZelda2Builder) }

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
    testImplementation("junit:junit:4.13.2")
}
