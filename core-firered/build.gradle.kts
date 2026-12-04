plugins {
    id("com.android.library")
}

// :core-firered (Game Boy Advance: Pokemon FireRed, US). A gbarecomp port from ../../firered-src (local branch `nebulos-local`, never pushed; its engine copy is the
// Minish Cap one, with the Nebulos patch). No game code in the app: the Mac builder (Accreator) recompiles the player's own ROM to C and compiles it for the
// device (mac-builder/prep_extra.py, _gba3_library); the library is staged and loaded at run time (StagedGameLibrary). No GBA BIOS either.
// SDL2 is linked statically, its Java package renamed to com.noryan.nebulos.core.firered.sdl (firered-src/nebulos/rename_sdl.sh; run it once before building).
val port = file("../../firered-src")
val gameAssets = file("build/generated/fireredAssets")

android {
    namespace = "com.noryan.nebulos.core.firered"
    compileSdk = 37
    ndkVersion = "28.2.13676358"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                targets("FireRedRecomp")     // libfirered_main.so (the engine; the game itself comes from the Mac)
                arguments += listOf("-DANDROID_STL=c++_static", "-DCMAKE_BUILD_TYPE=Release")
            }
        }
    }
    externalNativeBuild { cmake { path = file("src/main/cpp/CMakeLists.txt"); version = "3.31.6" } }
    sourceSets {
        getByName("main") {
            java.srcDirs("src/main/java", port.resolve("nebulos/deps/SDL2/android-project/app/src/main/java"))
            assets.srcDir(gameAssets)
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

// The game's settings files (assets/firered/game.toml and config/firered_usa.toml): addresses and identity only, no game data.
val packFireRedSettings = tasks.register<Sync>("packFireRedSettings") {
    into(gameAssets)
    into("firered") { from(port.resolve("variants/firered")) { include("game.toml", "config/firered_usa.toml") } }
}
tasks.named("preBuild") { dependsOn(packFireRedSettings) }

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
    testImplementation("junit:junit:4.13.2")
}
