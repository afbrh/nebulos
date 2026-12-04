import java.security.MessageDigest

plugins {
    id("com.android.library")
}

// :core-ssb (Nintendo 64: Super Smash Bros., US v1.0 = SHA-1 e2929e10...). BattleShip (JRickey, MIT; ssb-decomp-re, libultraship and Torch, all MIT/permissive) is consumed from
// ../../battleship-src (local branch `nebulos-local`, never pushed). Its game library libssb_main.so holds the decompiled game's code, so the APK does NOT carry it: the Mac
// builder (Accreator) builds it with ../../battleship-src/nebulos/build_native.sh (NDK 29) and copies it to the device (StagedGameLibrary). The two libraries that hold no
// game code ride in the APK: libSDL2_ssb.so (SDL2 with the Java package renamed to com.noryan.nebulos.core.ssb.sdl by ../../battleship-src/nebulos/rename_sdl.sh) and
// libtorch_runner.so (Torch, the ROM converter), both copied into nebulos/jniLibs/arm64-v8a. f3d.o2r (Fast3D shaders), config.yml and yamls/ (Torch recipes) ride in
// assets/ssb/ssbdata.zip and are unpacked into files/ssb on first launch. See README-ssb.md.
val port = file("../../battleship-src")
val dataZipDir = file("build/generated/ssbAssets")

android {
    namespace = "com.noryan.nebulos.core.ssb"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets {
        getByName("main") {
            java.srcDirs("src/main/java", port.resolve("nebulos/deps/SDL2/android-project/app/src/main/java"))
            jniLibs.srcDirs(port.resolve("nebulos/jniLibs"))
            assets.srcDir(dataZipDir)
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    buildFeatures { buildConfig = true }
    packaging { jniLibs { useLegacyPackaging = true } }   // the engine's libraries are loaded by name from the native library folder
}

// f3d.o2r + the Torch recipes, in one reproducible zip (fixed timestamps), plus its digest (the launcher re-unpacks when it changes).
val packSsbData = tasks.register<Zip>("packSsbData") {
    archiveFileName.set("ssbdata.zip")
    destinationDirectory.set(dataZipDir.resolve("ssb"))
    isPreserveFileTimestamps = false
    isReproducibleFileOrder = true
    from(port.resolve("f3d.o2r"))
    from(port.resolve("config.yml"))
    from(port.resolve("yamls")) { into("yamls") }
    doLast {
        val zip = archiveFile.get().asFile
        val md5 = MessageDigest.getInstance("MD5").digest(zip.readBytes()).joinToString("") { "%02x".format(it) }
        File(zip.parentFile, "ssbdata.version").writeText(md5)
    }
}
tasks.named("preBuild") { dependsOn(packSsbData) }

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
}
