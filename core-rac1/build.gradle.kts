plugins {
    id("com.android.library")
}

// :core-rac1 (PS2: Ratchet & Clank 1, USA SCUS-97199 / PAL SCES-50916). rac-rs (../../rac1-src, GPL-3, AsobiCodes/rac-rs) as a one-game core: the PS2 code of the user's own disc is
// recompiled to Rust ON THE MAC (setup.sh --no-build, then cargo for aarch64-linux-android) into ONE library, librac1_android.so (winit + android-activity GameActivity inside).
// It holds the game's recompiled code: PERSONAL USE ONLY, never published. The disc image is read in place (the game streams from it, as on the PS2).
val src = file("../../rac1-src")
val jni = file("build/rac1Jni")
val seeds = file("build/generated/rac1Assets")

android {
    namespace = "com.noryan.nebulos.core.rac1"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets { getByName("main") { jniLibs.srcDirs(jni); assets.srcDir(seeds) } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

// The recompiled game library from the Mac build (../../rac1-src: cargo build --release --target aarch64-linux-android -p rac1-android, target dir ../../rac1-target, then llvm-strip --strip-unneeded to rac1-target/stage/).
val syncRac1Lib = tasks.register<Sync>("syncRac1Lib") {
    into(jni)
    from(file("../../rac1-target/stage/librac1_android.so")) { into("arm64-v8a") }
}
// The recompiler's stub list the game reads at start (ORACLE_STUBS).
val syncRac1Assets = tasks.register<Sync>("syncRac1Assets") {
    into(seeds)
    from(src.resolve("oracle/stubs.txt")) { into("rac1") }
}
tasks.named("preBuild") { dependsOn(syncRac1Lib, syncRac1Assets) }

dependencies {
    api(project(":nebulos-api"))
    implementation("androidx.core:core-ktx:1.13.1")
    api("androidx.games:games-activity:4.4.0")
    api("androidx.appcompat:appcompat:1.7.0")
}
