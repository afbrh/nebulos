plugins {
    id("com.android.library")
}

// :core-sly (PS2: Sly Cooper and the Thievius Raccoonus, Sly 2: Band of Thieves, Sly 3: Honor Among Thieves). SafeHouse (github.com/FridiNaTor1/SafeHouse: native PC/Android ports built on
// ProjectCane and the Sly 2 / Sly 3 decompilations, no license file: personal use only, never publish) as built from ../../safehouse-src. Its Android sources and native libraries are
// staged here by stage.py (SDL2's Java package renamed org.slysdl.app, the shared native libraries renamed to Nebulos-unique names). See README-sly.md.
android {
    namespace = "org.safehouse.android"
    compileSdk = 37
    defaultConfig {
        minSdk = 30
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets {
        getByName("main") {
            java.srcDirs("src/main/java", "staged/java")
            res.srcDirs("staged/res")
            jniLibs.srcDirs("staged/jniLibs")
        }
    }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    packaging { jniLibs { useLegacyPackaging = true } }   // the Turnip hooks are loaded by path from the native library folder
}

dependencies {
    api(project(":nebulos-api"))
    implementation(project(":recomp-common"))     // assets/eden_turnip_driver.zip
    implementation("androidx.core:core-ktx:1.13.1")
}
