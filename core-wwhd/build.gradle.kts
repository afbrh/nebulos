plugins {
    id("com.android.library")
}

// :core-wwhd (Wii U: The Legend of Zelda: The Wind Waker HD only). The native runtime is WindWakerHD-Android-Plus (MPL-2.0), a static
// recompilation of the game with GX2 on Vulkan: sources in ../../wwhd-src (local branch `nebulos`, patches in core-wwhd/patches),
// built with CMake into libwwhd.so exactly like the project's own "-PwwhdDeviceRecomp" APK: the library contains NO game code.
// The game's PowerPC code is translated from the user's own .wua on the device (LLVM, built once for Android into ../../wwhd-llvm/install
// with ../../wwhd-llvm/build-llvm.sh). See README-wwhd.md.
val wwhdSrc = file("../../wwhd-src")
val wwhdLlvm = file("../../wwhd-llvm/install")
// when the sources are not on this Mac (2026-12-02: wwhd-src is gone), the libraries from the last build are used (prebuilt-libs/, never committed)
val wwhdFromSource = File(wwhdSrc, "CMakeLists.txt").isFile

android {
    namespace = "com.noryan.nebulos.core.wwhd"
    compileSdk = 37
    ndkVersion = "27.3.13750724"

    buildFeatures { buildConfig = true }

    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        buildConfigField("String", "VERSION_NAME", "\"WindWakerHD-Android-Plus 1.11.1 (nebulos)\"")
        if (wwhdFromSource) externalNativeBuild {
            cmake {
                targets("wwhd")
                arguments(
                    "-DANDROID_STL=c++_static",
                    "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON",
                    "-DWWHD_DEVICE_RECOMP=ON",
                    "-DWWHD_LLVM_DIR=${wwhdLlvm.absolutePath}",
                )
            }
        }
    }

    buildTypes {
        release { if (wwhdFromSource) externalNativeBuild { cmake { arguments("-DCMAKE_BUILD_TYPE=Release") } } }
        // the runtime is unusably slow at -O0 (the project's own note): optimised with debug info
        debug { if (wwhdFromSource) externalNativeBuild { cmake { arguments("-DCMAKE_BUILD_TYPE=RelWithDebInfo") } } }
    }

    if (wwhdFromSource) externalNativeBuild {
        cmake {
            path = File(wwhdSrc, "CMakeLists.txt")
            version = "3.31.6"
        }
    }
    sourceSets { getByName("main") { if (!wwhdFromSource) jniLibs.srcDir("prebuilt-libs") } }

    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}

dependencies {
    api(project(":nebulos-api"))
    implementation("androidx.core:core-ktx:1.13.1")
    testImplementation("junit:junit:4.13.2")
}
