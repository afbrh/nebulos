plugins {
    id("com.android.library")
}

// :core-mpr (Nintendo Switch: Metroid Prime Remastered 1.0.0 only): PrimeRecomp (MIT; ../../primerecomp-src, local branch nebulos-local, never pushed)
// with direct execution of the game's own ARM64 code. Its runtime, libmpr_main.so, is a target of :core-smo's CMake (same SDL3, FFmpeg, shaderc and
// adrenotools); this module adds the descriptor, the screen (`:mpr` process) and the first-launch extraction (hactool, libhactool.so from :core-smo).
android {
    namespace = "com.noryan.nebulos.core.mpr"
    compileSdk = 37
    defaultConfig { minSdk = 30 }
    // the runtime's own letters for the button icons it draws (Baloo 2, SIL OFL 1.1, with its licence): runtime/paths.c copies them at the first start
    sourceSets { getByName("main") { assets.srcDirs("../../primerecomp-src/third_party/fonts/Baloo2") } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}

dependencies {
    api(project(":core-smo"))
    implementation("androidx.core:core-ktx:1.13.1")
}
