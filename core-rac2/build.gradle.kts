plugins {
    id("com.android.library")
}

// :core-rac2 (PS2: Ratchet & Clank 2 / Going Commando, USA v2.00 SCUS-97268 / PAL SCES-51607). rac-rs2 (../../rac2-src, GPL-3, AsobiCodes/rac-rs2) as a one-game core: the PS2 code of the user's own disc is
// recompiled to Rust ON THE MAC (setup.sh --no-build, then cargo for aarch64-linux-android) into ONE library, librac2_android.so (winit + android-activity GameActivity inside).
// It holds the game's recompiled code: PERSONAL USE ONLY, never published. The disc image is read in place (the game streams from it, as on the PS2).
val src = file("../../rac2-src")
val jni = file("build/rac2Jni")

android {
    namespace = "com.noryan.nebulos.core.rac2"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets { getByName("main") { jniLibs.srcDirs(jni) } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }
}

// The recompiled game library from the Mac build (../../rac2-src: cargo build --release --target aarch64-linux-android -p rac2-android, target dir ../../rac2-target, then llvm-strip --strip-unneeded to rac2-target/stage/).
val syncRac2Lib = tasks.register<Sync>("syncRac2Lib") {
    into(jni)
    from(file("../../rac2-target/stage/librac2_android.so")) { into("arm64-v8a") }
}
tasks.named("preBuild") { dependsOn(syncRac2Lib) }

dependencies {
    api(project(":nebulos-api"))
    implementation("androidx.core:core-ktx:1.13.1")
    api("androidx.games:games-activity:4.4.0")
    api("androidx.appcompat:appcompat:1.7.0")
}
