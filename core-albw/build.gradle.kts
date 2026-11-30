plugins {
    id("com.android.library")
}

// :core-albw (Nintendo 3DS: The Legend of Zelda: A Link Between Worlds). The native port is 32-bit: it runs in a program of its own inside Nebulos
// (../../albw-src/nebulos/host32: an SDL stand-in and a loader), which this module starts and shows. Build that first: albw-src/nebulos/build32.sh.
// The game's library (decompiled game code) is NOT part of the app: albw-src/nebulos/push.sh puts it on the device. See README-albw.md.
val port = file("../../albw-src/nebulos")
val program = port.resolve("out/app")     // arm64-v8a/libalbw_game32.so + libalbw_sdl32.so (32-bit; run, never loaded into the app)

android {
    namespace = "com.noryan.nebulos.core.albw"
    compileSdk = 37
    ndkVersion = "30.0.16248370"
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
        externalNativeBuild { cmake { targets("albw_host") } }
    }
    externalNativeBuild { cmake { path = port.resolve("host32/CMakeLists.txt"); version = "3.31.6" } }
    sourceSets { getByName("main") { jniLibs.srcDirs(program) } }
    packaging { jniLibs.useLegacyPackaging = true }          // the program is started from the native library folder
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}

tasks.matching { it.name == "preBuild" }.configureEach {
    doFirst { require(program.resolve("arm64-v8a/libalbw_game32.so").isFile) { "Build the game program first: ${port.resolve("build32.sh")}" } }
}

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    testImplementation("junit:junit:4.13.2")
}
