plugins {
    id("com.android.library")
}

// :core-msr (Nintendo 3DS: Metroid: Samus Returns). Only a launcher: the native port (msr2ds) is its own app (io.github.gminustwo.msrnative), built
// from ../../msr-src and installed beside Nebulos. See README-msr.md.
android {
    namespace = "com.noryan.nebulos.core.msr"
    compileSdk = 37
    defaultConfig { minSdk = 30 }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}

dependencies {
    api(project(":nebulos-api"))
}
