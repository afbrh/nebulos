plugins {
    id("com.android.library")
}

// :core-emerald (Game Boy Advance: Pokemon Emerald, US). EmeraldRecomp (github.com/mstan/EmeraldRecomp) on the gbarecomp engine, from
// ../../emerald-src (local branch `nebulos-local`, never pushed), WITHOUT any game code: on first launch the device recompiles the player's own ROM to C
// (gba_recompile, by the port's address lists) and compiles it with TinyCC (libemeraldbuild.so). No GBA BIOS either: the engine serves its calls itself.
// SDL2 is linked statically, its Java package renamed to com.noryan.nebulos.core.emerald.sdl (emerald-src/nebulos/rename_sdl.sh; run it once before
// building). See README-emerald.md.
val port = file("../../emerald-src")
val engine = port.resolve("gbarecomp")
val tcc = file("../../ph-src/third_party/tinycc")
val builderAssets = file("build/generated/emeraldAssets")

android {
    namespace = "com.noryan.nebulos.core.emerald"
    compileSdk = 37
    ndkVersion = "28.2.13676358"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                targets("EmeraldRecomp")     // libemerald_main.so (the engine; the game itself comes from the Mac)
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

// What the on-device builder needs (assets/emeraldbuild): the headers the game's C includes (flat), TinyCC's own headers, the port's address lists; and
// the game's settings file (assets/emerald/game.toml).
val packEmeraldBuilder = tasks.register<Sync>("packEmeraldBuilder") {
    into(builderAssets)
    into("emerald") { from(port.resolve("variants/emerald")) { include("game.toml", "config/emerald_usa.toml") } }
}
tasks.named("preBuild") { dependsOn(packEmeraldBuilder) }

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
    testImplementation("junit:junit:4.13.2")
}
