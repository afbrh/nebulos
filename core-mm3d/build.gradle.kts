plugins {
    id("com.android.library")
}

android {
    namespace = "com.noryan.nebulos.core.mm3d"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        // The fork's library declares a "version" flavor dimension (vanilla/googlePlay); vanilla = sideload build.
        missingDimensionStrategy("version", "vanilla")
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs.useLegacyPackaging = true } // libadrenotools custom-driver loading needs extracted libs
}

dependencies {
    implementation(project(":nebulos-api"))
    // mm3d-src/src/android (:app converted to a library, branch nebulos-core) via includeBuild in settings.gradle.kts.
    // Java package org.citra.citra_emu and libcitra-android.so are the SAME as Azahar's, so this core REPLACES :core-azahar (parked).
    implementation("io.github.otpr26:mm3d-app:embedded") {
        attributes {
            attribute(
                com.android.build.api.attributes.ProductFlavorAttr.of("version"),
                objects.named(com.android.build.api.attributes.ProductFlavorAttr::class.java, "vanilla"),
            )
        }
    }
    implementation("androidx.appcompat:appcompat:1.7.0")
    implementation("androidx.core:core-ktx:1.13.1")
}
