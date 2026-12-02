plugins {
    id("com.android.library")
}

// :core-nsmbu (Nintendo Switch: New Super Mario Bros. U Deluxe, a 32-bit game). The port in ../../nsmbud-research/trial32: the game's own AArch32 code runs on the CPU
// in a 32-bit program of its own, against the shared runtime's kernel, services and graphics layer built for armv7. This module adds the app's side (host.c, arm64) and
// the game's screen, first-launch setup and 4:3 layouts. The 32-bit program is built outside Gradle, first: nsmbud-research/trial32/build.sh. See README-nsmbu.md.
val port = file("../../nsmbud-research/trial32")
val program = port.resolve("build/nebulos")                    // arm64-v8a/libnsmbu_game32.so (a 32-bit program, run, never loaded) + its shader compiler

android {
    namespace = "com.noryan.nebulos.core.nsmbu"
    compileSdk = 37
    ndkVersion = "30.0.16248370"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild { cmake { targets("nsmbu_host") } }
    }
    externalNativeBuild { cmake { path = port.resolve("host/CMakeLists.txt"); version = "3.31.6" } }
    sourceSets { getByName("main") { jniLibs.srcDirs(program) } }
    packaging { jniLibs.useLegacyPackaging = true }          // the program is started from the native library folder
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}

tasks.matching { it.name == "preBuild" }.configureEach {
    doFirst { require(program.resolve("arm64-v8a/libnsmbu_game32.so").isFile) { "Build the game program first: ${port.resolve("build.sh")}" } }
}

dependencies {
    api(project(":core-smo"))        // libhactool.so
    api(project(":recomp-common"))
    api(project(":nebulos-api"))
}
