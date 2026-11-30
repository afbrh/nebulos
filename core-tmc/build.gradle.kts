plugins {
    id("com.android.library")
}

// :core-tmc (Game Boy Advance: The Legend of Zelda: The Minish Cap, US). MinishCapRecomp (github.com/mstan/MinishCapRecomp) on the gbarecomp engine, from
// ../../minish-src (local branch `nebulos-local`, never pushed), WITHOUT any game code: on first launch the device recompiles the player's own ROM to C
// (gba_recompile, by the port's address lists) and compiles it with TinyCC (libtmcbuild.so). No GBA BIOS either: the engine serves its calls itself.
// SDL2 is linked statically, its Java package renamed to com.noryan.nebulos.core.tmc.sdl (minish-src/nebulos/rename_sdl.sh; run it once before
// building). See README-tmc.md.
val port = file("../../minish-src")
val engine = port.resolve("gbarecomp")
val tcc = file("../../ph-src/third_party/tinycc")
val builderAssets = file("build/generated/tmcAssets")

android {
    namespace = "com.noryan.nebulos.core.tmc"
    compileSdk = 37
    ndkVersion = "28.2.13676358"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                targets("MinishCapRecomp", "tmcbuild")     // libminish_main.so (the engine), libtmcbuild.so (recompiler + TinyCC)
                arguments += listOf("-DANDROID_STL=c++_static", "-DCMAKE_BUILD_TYPE=Release", "-DNEBULOS_TCC_DIR=${tcc.absolutePath}")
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

// What the on-device builder needs (assets/tmcbuild): the headers the game's C includes (flat), TinyCC's own headers, the port's address lists; and
// the game's settings file (assets/tmc/game.toml).
val packTmcBuilder = tasks.register<Sync>("packTmcBuilder") {
    into(builderAssets)
    into("tmcbuild/include") {
        from(engine.resolve("src/armv4t")) { include("runtime_arm.h", "runtime_wait_inline.h", "runtime_wait_model.h") }
        from(engine.resolve("external/arm-recomp-core/profiles/armv4t_gba")) { include("runtime_arm_types.h") }
        from(port.resolve("src/ondevice/include")) { include("native_program.h") }
        from(port.resolve("src/ondevice/include/system"))
        from(tcc.resolve("include"))
    }
    into("tmcbuild/symbols") { from(port.resolve("symbols")) { include("minishcap.toml", "minishcap_reviewed.toml") } }
    into("tmc") { from(port) { include("game.toml") } }
}
tasks.named("preBuild") { dependsOn(packTmcBuilder) }

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
    testImplementation("junit:junit:4.13.2")
}
