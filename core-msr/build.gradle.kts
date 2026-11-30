plugins {
    id("com.android.library")
}

// :core-msr (Nintendo 3DS: Metroid: Samus Returns). The native port msr2ds (GPL-3.0-or-later and GPL-2.0-or-later) from ../../msr-src (local branch `nebulos-local`, never pushed):
// its program is built here (libmsr_main.so with SDL2 inside, and libadrenotools for the Turnip driver it carries). The library recompiled from the
// user's game is NOT part of the app (msr-src/nebulos/build.sh makes it, push.sh puts it on the device). Run msr-src/nebulos/rename_sdl.sh and
// build.sh once before building this. See README-msr.md.
val port = file("../../msr-src")
val sdl = port.resolve("nebulos/deps/SDL2-nebulos")

android {
    namespace = "com.noryan.nebulos.core.msr"
    compileSdk = 37
    ndkVersion = "27.3.13750724"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild {
            cmake {
                targets("msr-native", "msr_adrenotools", "msr_hook_impl", "msr_main_hook")
                arguments += listOf(
                    "-DCMAKE_BUILD_TYPE=Release", "-DANDROID_STL=c++_static", "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON", "-DMSR_NEBULOS=ON",
                    "-DMSR_SDL2_SOURCE=${sdl.absolutePath}", "-DMSR_ZSTD_SOURCE=${port.resolve("nebulos/deps/zstd").absolutePath}",
                    "-DMSR_PNG_SOURCE=${port.resolve("nebulos/deps/libpng").absolutePath}",
                )
            }
        }
    }
    externalNativeBuild { cmake { path = port.resolve("native/CMakeLists.txt"); version = "3.31.6" } }
    sourceSets {
        getByName("main") {
            java.srcDirs("src/main/java", sdl.resolve("android-project/app/src/main/java"))
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))     // assets/eden_turnip_driver.zip, the Turnip driver the game draws with
}
