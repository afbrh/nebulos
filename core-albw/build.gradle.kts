plugins {
    id("com.android.library")
}

// :core-albw (Nintendo 3DS: The Legend of Zelda: A Link Between Worlds). Only a launcher: the native port is a 32-bit (armeabi-v7a) program, which a 64-bit
// app cannot load, so it is its own app (org.albw.port) built from ../../albw-src (nebulos/build.sh there) and installed beside Nebulos. See README-albw.md.
android {
    namespace = "com.noryan.nebulos.core.albw"
    compileSdk = 37
    defaultConfig { minSdk = 30 }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
}

dependencies {
    api(project(":nebulos-api"))
}
