plugins {
    id("com.android.library")
}

// :core-nsmbw (Nintendo Wii: New Super Mario Bros. Wii, USA revision 2). The NSMBW static recompilation (../../nsmbw-work/src, branch android-core) as a one-game core:
// the runtime and the translated game are ONE library, libnsmbw_main.so (SDL3 static inside), built by ../../nsmbw-work/build_android.sh. It holds the game's recompiled code:
// PERSONAL USE ONLY, never published. The disc contents are extracted on the device from the user's own disc image by libnodtool.so (nod's nodtool). See README-nsmbw.md.
val work = file("../../nsmbw-work")
val jni = work.resolve("nebulos-jniLibs")
val seeds = file("build/generated/nsmbwAssets")

android {
    namespace = "com.noryan.nebulos.core.nsmbw"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets { getByName("main") { jniLibs.srcDirs(jni); assets.srcDir(seeds) } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }   // libnodtool.so is run as a program from the native library folder
}

// The files the runtime wants next to itself (it looks in $NSMBW_EXE_DIR): the DSP coefficient ROM and the two start-up seeds.
val syncNsmbwAssets = tasks.register<Sync>("syncNsmbwAssets") {
    into(seeds)
    from(work.resolve("src/runtime/assets/dsp/dsp_coef.bin")) { into("nsmbw") }
    from(work.resolve("src/projects/nsmbw/assets/pipeline/initial_pipeline_cache.db")) { into("nsmbw") }
    from(work.resolve("src/projects/nsmbw/assets/textures/initial_texture_preload.txt")) { into("nsmbw") }
    from(work.resolve("src/runtime/assets/wii")) { into("nsmbw/wii_bootstrap") }   // the Wii's first-run NAND payload (wc24 files)
}
tasks.named("preBuild") { dependsOn(syncNsmbwAssets) }

dependencies {
    api(project(":nebulos-api"))
    api(project(":recomp-common"))
    implementation("androidx.core:core-ktx:1.13.1")
}
