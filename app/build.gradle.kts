import com.android.build.api.artifact.SingleArtifact
import com.android.build.api.instrumentation.AsmClassVisitorFactory
import com.android.build.api.instrumentation.ClassContext
import com.android.build.api.instrumentation.ClassData
import com.android.build.api.instrumentation.FramesComputationMode
import com.android.build.api.instrumentation.InstrumentationParameters
import com.android.build.api.instrumentation.InstrumentationScope
import org.objectweb.asm.ClassVisitor
import org.objectweb.asm.MethodVisitor
import org.objectweb.asm.Opcodes
import java.util.Properties

plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.plugin.compose")
    id("com.google.devtools.ksp") version "2.3.12"
    id("com.google.dagger.hilt.android") version "2.60.1"
}

android {
    // NebulosApp extends NebulosHiltApplication, which :core-watermelonds provides; a build without that core gets a plain stand-in.
    if (rootProject.findProject(":core-watermelonds") == null) sourceSets.getByName("main").kotlin.directories.add("src/noWatermelon/java")
    namespace = "com.noryan.nebulos"
    compileSdk = 37
    ndkVersion = "30.0.16248370"   // AGP needs one to find the strip tool for the native libraries

    defaultConfig {
        applicationId = "com.noryan.nebulos"
        minSdk = 30
        targetSdk = 35
        // Release numbering is a plain count: every release adds 1 to versionName (the 9th release is "9"). versionCode also adds 1 per
        // release; it is 22 for release 20 (release 19 was 21, release 18 was 20, release 17 was 19, release 16 was 18, release 15 was 17, release 14 was 16, release 13 was 15, release 12 was 14, release 11 was 13, release 10 was 12, release 9 was 11) because 0.7.0 already used 10 and Android never installs a lower code over a higher one.
        versionCode = 24
        versionName = "22"
        ndk { abiFilters += "arm64-v8a" }
        // -Pnebulos.trial: the Mac builder's trial app, installed beside Nebulos (own id, folders and saves). It is not offered as
        // a home screen, so installing it leaves the device's home choice alone.
        val trial = project.hasProperty("nebulos.trial")
        if (trial) applicationIdSuffix = ".trial"
        manifestPlaceholders["appLabel"] = if (trial) "Nebulos Trial" else "@string/app_name"
        manifestPlaceholders["homeCategory"] = if (trial) "com.noryan.nebulos.category.NOT_HOME" else "android.intent.category.HOME"
        // The trial cannot reach the ROMs folder or the real saves at all: it shows only what the computer put in its own folders.
        manifestPlaceholders["storagePermission"] = if (trial) "com.noryan.nebulos.permission.NOT_REQUESTED" else "android.permission.MANAGE_EXTERNAL_STORAGE"
        buildConfigField("boolean", "COMPUTER_LIBRARY_ONLY", trial.toString())
    }
    // Release signing: key + passwords live outside the repo (~/.nebulos-signing.properties, falling back to the legacy ~/.romcore-signing.properties); without it the release build is unsigned.
    val signingProps = Properties()
    listOf(".nebulos-signing.properties", ".romcore-signing.properties").map { File(System.getProperty("user.home"), it) }
        .firstOrNull { it.exists() }?.inputStream()?.use { signingProps.load(it) }
    signingConfigs {
        if (signingProps.isNotEmpty()) create("release") {
            storeFile = file(signingProps.getProperty("storeFile")); storePassword = signingProps.getProperty("storePassword")
            keyAlias = signingProps.getProperty("keyAlias"); keyPassword = signingProps.getProperty("keyPassword")
        }
    }
    buildTypes {
        // R8 is ON in debug too, so debug and release behave alike.
        getByName("debug") {
            isMinifyEnabled = true
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro")
        }
        getByName("release") {
            signingConfigs.findByName("release")?.let { signingConfig = it }
            isMinifyEnabled = true
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro")
        }
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    lint { checkReleaseBuilds = false }   // lintVital has tripped over cores' asset staging task wiring
    buildFeatures { compose = true; buildConfig = true }
    packaging {
        resources { excludes += "/META-INF/{AL2.0,LGPL2.1}" }
        // Several cores (adrenotools users: the Switch ports) load hook libs from nativeLibraryDir.
        jniLibs.useLegacyPackaging = true
        // -Pnebulos.base: the app as it may be downloaded. Libraries made from the user's own game are left out; the Mac builder
        // adds them (mac-builder/nebulos_builder.py apk).
        if (project.hasProperty("nebulos.base")) jniLibs.excludes += "**/libtphd_main.so"
        // Libraries holding the game's code (decompiled or recompiled) are never in the APK: the Mac builder makes them and the app takes them in
        // (nebulos-api StagedGameLibrary). The builder builds once with -Pnebulos.keepgamelibs=true to take them out of that build.
        if (!project.hasProperty("nebulos.keepgamelibs")) jniLibs.excludes += listOf(
            "**/libzelda3_main.so", "**/libsmw_main.so", "**/libsupermetroid_main.so", "**/libsms.so", "**/libsoh.so", "**/lib2ship.so",
        )
        // Programs shipped as native libraries (:core-otherm's compiler and translator): packed exactly as built.
        jniLibs.keepDebugSymbols += "**/libotm_*.so"
        jniLibs.pickFirsts += listOf(
            "lib/arm64-v8a/libhook_impl.so", "lib/arm64-v8a/libmain_hook.so",
            "lib/arm64-v8a/libgsl_alloc_hook.so", "lib/arm64-v8a/libfile_redirect_hook.so",
            "lib/arm64-v8a/libc++_shared.so", "lib/arm64-v8a/libusb-1.0.so",
            "lib/arm64-v8a/libVkLayer_khronos_validation.so", "lib/arm64-v8a/libSPIRV-Tools-shared.so",
            "lib/arm64-v8a/libshaderc_shared.so", "lib/arm64-v8a/libavcodec.so", "lib/arm64-v8a/libavformat.so",
            "lib/arm64-v8a/libavutil.so", "lib/arm64-v8a/libswscale.so", "lib/arm64-v8a/libswresample.so",
        )
    }
}

dependencies {
    implementation(project(":nebulos-api"))
    // Core modules are optional at build time: each is linked in only if its module exists in settings.gradle.kts.
    // CoreBootstrap.kt finds and registers them reflectively, so nothing here is referenced from code directly.
    // Override with -Pnebulos.cores=none or -Pnebulos.cores=azahar,ph to link a subset (e.g. while a core is mid-work).
    val wanted = (findProperty("nebulos.cores") as String?)?.split(",")?.map { it.trim() }
    listOf("dolphin", "azahar", "watermelonds", "mm3d", "dusklight", "shipwright", "twoship", "wwhd", "jak", "sotc", "gow", "botw", "totk", "darkcloud", "darkchronicle", "ico", "smo", "galaxy", "sunshine", "echoes", "corruption", "tphd", "longshot", "dread", "mp4", "sshd", "swsh", "sm64", "wonder", "sm3dw", "las", "eow", "zelda3", "supermetroid", "smw", "smg2", "zelda1", "smb1", "metroid1", "albw", "msr", "mzm", "mfusion", "fsw", "nsmbu", "otherm", "ph", "mpr", "st", "oracles", "tmc", "emerald", "ruby", "firered", "gb", "smb3", "zelda2", "sly", "nsmbw", "tww").forEach { id ->
        if ((wanted == null || id in wanted) && rootProject.findProject(":core-$id") != null) implementation(project(":core-$id"))
    }

    implementation(platform("androidx.compose:compose-bom:2024.09.02"))
    implementation("androidx.compose.ui:ui")
    implementation("androidx.compose.ui:ui-graphics")
    implementation("androidx.compose.material3:material3")
    implementation("androidx.core:core-ktx:1.13.1")
    implementation("androidx.core:core-splashscreen:1.0.1")
    implementation("androidx.lifecycle:lifecycle-runtime-ktx:2.8.4")
    implementation("androidx.lifecycle:lifecycle-runtime-compose:2.8.4")
    implementation("androidx.lifecycle:lifecycle-viewmodel-compose:2.8.4")
    implementation("androidx.activity:activity-compose:1.9.1")
    implementation("androidx.room:room-runtime:2.8.5")
    implementation("androidx.room:room-ktx:2.8.5")
    ksp("androidx.room:room-compiler:2.8.5")
    implementation("com.google.dagger:hilt-android:2.60.1")
    ksp("com.google.dagger:hilt-android-compiler:2.60.1")
    implementation("org.jetbrains.kotlinx:kotlinx-coroutines-android:1.8.1")
    testImplementation("junit:junit:4.13.2")
    // The versions the app has been shipping (until 2026-11-29 a since-removed core asked for them); kept so no core sees an older one.
    constraints {
        listOf("androidx.core:core:1.19.0", "androidx.core:core-ktx:1.19.0", "androidx.compose.runtime:runtime:1.11.4",
            "androidx.compose.ui:ui:1.11.4", "androidx.compose.foundation:foundation:1.11.4", "androidx.compose.animation:animation:1.11.4",
            "androidx.compose.material:material-ripple:1.11.4", "androidx.compose.material3:material3:1.4.0",
            "androidx.compose.material:material-icons-core:1.7.8", "androidx.activity:activity:1.13.0", "androidx.activity:activity-ktx:1.13.0",
            "androidx.activity:activity-compose:1.13.0", "androidx.window:window:1.5.1", "androidx.window:window-core:1.5.1",
            "androidx.tracing:tracing:1.3.0", "androidx.documentfile:documentfile:1.1.0", "androidx.swiperefreshlayout:swiperefreshlayout:1.2.0",
            "androidx.exifinterface:exifinterface:1.4.2", "androidx.annotation:annotation-experimental:1.5.1").forEach { implementation(it) }
    }
}

// The app has shipped one old Material, 1.12.0 (newer drops R.attr.colorPrimary -> NoSuchFieldError); other cores ask for
// 1.13-1.14. One Material in the APK: force the old one.
configurations.configureEach {
    resolutionStrategy.force("com.google.android.material:material:1.12.0")
    // Room's annotation processor: the newer of these were what the build already used (a since-removed processor asked for them).
    if (name.contains("ksp", ignoreCase = true)) resolutionStrategy.force("com.google.guava:guava:33.6.0-jre", "org.jetbrains.kotlin:kotlin-metadata-jvm:2.3.21", "com.google.devtools.ksp:symbol-processing-api:2.3.12")
    // One Lifecycle version for every core. 2.11.0 is what the app has been shipping; without a pin the cores' requests resolve to an older mix.
    resolutionStrategy.eachDependency { if (requested.group == "androidx.lifecycle") useVersion("2.11.0") }
    // com.atlassian.commonmark:commonmark 0.13 and org.commonmark:commonmark 0.22 ship identical packages.
    exclude(group = "com.atlassian.commonmark")
}

// Security policy: the packaged manifest must never request network access. Fails assemble if any library re-adds it.
tasks.register("verifyNoNetworkPermission") {
    val manifest = layout.buildDirectory.file("intermediates/merged_manifests/release/processReleaseManifest/AndroidManifest.xml")
    doLast {
        val text = manifest.get().asFile.readText()
        check(!text.contains("android.permission.INTERNET")) { "Merged manifest requests android.permission.INTERNET; Nebulos must not use the network." }
    }
}
tasks.matching { it.name == "assembleRelease" }.configureEach { finalizedBy("verifyNoNetworkPermission") }

// Nebulos never turns with the device and never reads the accelerometer, whatever an engine or library in it asks for.

/** Every activity, including those that libraries bring, is declared landscape (one way up: not sensorLandscape). */
abstract class LockLandscape : DefaultTask() {
    @get:InputFile abstract val merged: RegularFileProperty
    @get:OutputFile abstract val locked: RegularFileProperty

    @TaskAction fun run() {
        val xml = merged.get().asFile.readText()
            .replace(Regex("""\s+android:screenOrientation="[^"]*""""), "")
            .replace(Regex("""<activity(?=[\s/>])"""), """<activity android:screenOrientation="landscape"""")
        locked.get().asFile.writeText(xml)
    }
}

/**
 * Rewrites every compiled class in the app: a request for a screen orientation at run time (SDL and the emulators make them)
 * becomes a request for plain landscape, and a sensor listener goes through NoAccelerometer, which refuses the accelerometer.
 */
abstract class StillScreen : AsmClassVisitorFactory<InstrumentationParameters.None> {
    override fun isInstrumentable(classData: ClassData) = classData.className != "com.noryan.nebulos.api.NoAccelerometer"

    override fun createClassVisitor(classContext: ClassContext, nextClassVisitor: ClassVisitor): ClassVisitor =
        object : ClassVisitor(Opcodes.ASM9, nextClassVisitor) {
            override fun visitMethod(access: Int, name: String?, descriptor: String?, signature: String?, exceptions: Array<out String>?): MethodVisitor =
                object : MethodVisitor(Opcodes.ASM9, super.visitMethod(access, name, descriptor, signature, exceptions)) {
                    override fun visitMethodInsn(opcode: Int, owner: String, name: String, descriptor: String, isInterface: Boolean) {
                        if (name == "setRequestedOrientation" && descriptor == "(I)V" && opcode != Opcodes.INVOKESTATIC) {
                            super.visitInsn(Opcodes.POP)
                            super.visitInsn(Opcodes.ICONST_0)     // SCREEN_ORIENTATION_LANDSCAPE
                        }
                        if (owner == "android/hardware/SensorManager" && name == "registerListener" && descriptor.startsWith("(Landroid/hardware/SensorEventListener;")) {
                            super.visitMethodInsn(Opcodes.INVOKESTATIC, "com/noryan/nebulos/api/NoAccelerometer", name,
                                "(Landroid/hardware/SensorManager;" + descriptor.substring(1), false)
                            return
                        }
                        super.visitMethodInsn(opcode, owner, name, descriptor, isInterface)
                    }
                }
        }
}

androidComponents {
    onVariants { variant ->
        val lock = tasks.register<LockLandscape>("lockLandscape${variant.name.replaceFirstChar { it.uppercase() }}")
        variant.artifacts.use(lock).wiredWithFiles(LockLandscape::merged, LockLandscape::locked).toTransform(SingleArtifact.MERGED_MANIFEST)
        variant.instrumentation.transformClassesWith(StillScreen::class.java, InstrumentationScope.ALL) {}
        variant.instrumentation.setAsmFramesComputationMode(FramesComputationMode.COPY_FRAMES)
    }
}
