// :shared — the code both the Android app (Nova) and the iOS app (iPhone Duo) use. Plain Kotlin only (no Android classes) in commonMain.
// iOS targets are switched on only where Xcode exists (see docs/ios-duo-plan.md); without Xcode this builds for Android alone.
plugins {
    id("org.jetbrains.kotlin.multiplatform")
    id("com.android.kotlin.multiplatform.library")
    id("org.jetbrains.kotlin.plugin.compose")
    id("org.jetbrains.compose")
}

val hasXcode = providers.exec { isIgnoreExitValue = true; commandLine("sh", "-c", "xcrun --sdk iphoneos --show-sdk-path >/dev/null 2>&1 && echo yes || echo no") }
    .standardOutput.asText.get().trim() == "yes"

kotlin {
    androidLibrary {
        namespace = "com.noryan.nebulos.shared"
        compileSdk = 37
        minSdk = 30
        androidResources { enable = true }
    }
    if (hasXcode) {
        val gba = rootProject.file("gbacore")
        listOf(iosArm64() to "device", iosSimulatorArm64() to "sim").forEach { (t, dir) ->
            t.binaries.framework { baseName = "NebulosShared"; isStatic = true }
            // mGBA + nb_gba.c as one static library (gbacore/build-ios.sh makes it)
            t.compilations.getByName("main").cinterops.create("gbacore") {
                defFile(project.file("src/nativeInterop/cinterop/gbacore.def"))
                includeDirs(gba)
                extraOpts("-libraryPath", "${gba}/build/$dir", "-staticLibrary", "libgbacore.a")
            }
            // NES: NESRecomp's cycle-accurate machine on its interpreter, any cartridge (nescore/build-ios.sh)
            val nes = rootProject.file("nescore")
            if (nes.resolve("build/$dir/libnescore.a").exists())
                t.compilations.getByName("main").cinterops.create("nescore") {
                    defFile(project.file("src/nativeInterop/cinterop/nescore.def"))
                    includeDirs(nes)
                    extraOpts("-libraryPath", "${nes}/build/$dir", "-staticLibrary", "libnescore.a")
                }
            // the recompiled DS games (dscore/build-ios.sh <ph|st> <rom>): PERSONAL builds, the libraries hold game code
            val ds = rootProject.file("dscore")
            listOf("ph" to "nbph_", "st" to "nbst_").forEach { (game, prefix) ->
                if (ds.resolve("build/$game/$dir-lib/lib${game}core.a").exists())
                    t.compilations.getByName("main").cinterops.create("${game}core") {
                        defFile(project.file("src/nativeInterop/cinterop/${game}core.def"))
                        includeDirs(ds)
                        compilerOpts("-DNBD_PREFIX=$prefix")
                        extraOpts("-libraryPath", "${ds}/build/$game/$dir-lib", "-staticLibrary", "lib${game}core.a")
                    }
            }
            // Ship of Harkinian (Ocarina of Time): the whole game and its libraries in one static library (shipcore/build-ios.sh)
            val ship = rootProject.file("shipcore")
            if (ship.resolve("build/$dir/libshipcore.a").exists())
                t.compilations.getByName("main").cinterops.create("shipcore") {
                    defFile(project.file("src/nativeInterop/cinterop/shipcore.def"))
                    includeDirs(ship)
                    extraOpts("-libraryPath", "${ship}/build/$dir", "-staticLibrary", "libshipcore.a")
                }
            // 2 Ship 2 Harkinian (Majora's Mask): shipcore/build-ios-2ship.sh
            if (ship.resolve("build/2ship-$dir/lib2shipcore.a").exists())
                t.compilations.getByName("main").cinterops.create("twoshipcore") {
                    defFile(project.file("src/nativeInterop/cinterop/twoshipcore.def"))
                    includeDirs(ship)
                    extraOpts("-libraryPath", "${ship}/build/2ship-$dir", "-staticLibrary", "lib2shipcore.a")
                }
            // the snesrev ports (A Link to the Past, ...): snescore/build-ios.sh <game> makes snescore/build/<game>/<sim|device>/lib<game>core.a
            val snes = rootProject.file("snescore")
            listOf("zelda3" to "nbz3_", "smw" to "nbsmw_", "sm" to "nbsm_").forEach { (game, prefix) ->
                if (snes.resolve("build/$game/$dir/lib${game}core.a").exists())
                    t.compilations.getByName("main").cinterops.create("${game}core") {
                        defFile(project.file("src/nativeInterop/cinterop/${game}core.def"))
                        includeDirs(snes)
                        compilerOpts("-DNBS_PREFIX=$prefix")
                        extraOpts("-libraryPath", "${snes}/build/$game/$dir", "-staticLibrary", "lib${game}core.a")
                    }
            }
        }
    }
    sourceSets {
        commonMain.dependencies {
            implementation(compose.runtime); implementation(compose.foundation); implementation(compose.ui)
            implementation(compose.material3); implementation(compose.components.resources)
        }
    }
}
