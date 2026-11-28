pluginManagement { repositories { google(); mavenCentral(); gradlePluginPortal() } }
dependencyResolutionManagement { repositories { google(); mavenCentral() } }
rootProject.name = "Nebulos"
include(":app", ":nebulos-api")

// -Pnebulos.cores=eden (or dolphin,eden ...) includes only those cores; without it every core is included. Needed when only some of the
// sibling *-src checkouts exist. app/build.gradle.kts reads the same property to link the matching modules.
val wantedCores = providers.gradleProperty("nebulos.cores").orNull?.split(",")?.map { it.trim() }
// Parked cores: the code stays in the tree but they are left out of the app (their games run emulated). Built only when named in
// -Pnebulos.cores; to bring one back, remove it here and add its id to CoreBootstrap.CORE_IDS.
val parkedCores = setOf("ico", "sotc", "darkchronicle")
fun want(id: String) = if (wantedCores == null) id !in parkedCores else id in wantedCores
// Each core agent adds its own line here when its module first builds:
// include(":core-retroarch", ":core-dolphin", ":core-primehack",
//         ":core-eden", ":core-azahar", ":core-watermelonds", ":core-armsx2")

// :core-eden (Switch). Eden's android project is consumed as a composite build (its :app was converted to a library).
if (want("eden")) include(":core-eden")
if (want("eden")) includeBuild("../eden-src/src/android") {
    name = "eden"
    dependencySubstitution { substitute(module("dev.eden_emu:app")).using(project(":app")) }
}

// :core-lichii (Switch 2). Lichii, via pavelgajdo/Lichii-Android (Hokkaido), GPLv3: ../lichii-android-src/src/android (:app converted to a library,
// package relocated to com.noryan.lichii, native library liblichii-android.so) as a composite build.
if (want("lichii")) include(":core-lichii")
if (want("lichii")) includeBuild("../lichii-android-src/src/android") {
    name = "lichii"
    dependencySubstitution { substitute(module("com.noryan.lichii:app")).using(project(":app")) }
}

// :core-watermelonds (Nintendo DS/DSi). WatermelonDS (melonDS-android fork) consumed as a composite build; its :app is a library.
// Local patches (NebulosBridge seam, JDK17/arm64-only) live in ../watermelonds-src (local commits, never pushed upstream).
if (want("watermelonds")) include(":core-watermelonds")
if (want("watermelonds")) includeBuild("../watermelonds-src") {
    name = "watermelonds"
    dependencySubstitution { substitute(module("me.magnum:app")).using(project(":app")) }
}

// :core-armsx2 (PS2). ARMSX2 (PCSX2 ARM fork, GPLv3): its android project (../armsx2-src/platforms/android, :app converted to a
// library) is consumed as a composite build. Explicit name: several included builds end in ".../android".
if (want("armsx2")) include(":core-armsx2")
if (want("armsx2")) includeBuild("../armsx2-src/platforms/android") {
    name = "armsx2"
    dependencySubstitution { substitute(module("com.armsx2:app")).using(project(":app")) }
}

// :core-dolphin (GameCube/Wii). Mainline Dolphin: native code from ../dolphin-src (CMake, branch `nebulos`),
// Java layer package-relocated into this module. See core-dolphin/README-dolphin.md.
if (want("dolphin")) include(":core-dolphin")

// :core-azahar (3DS). Azahar (Citra lineage, GPL-2.0-only): ../azahar-src/src/android (:app already a library) as a composite build.
if (want("azahar")) include(":core-azahar")
if (want("azahar")) includeBuild("../azahar-src/src/android") {
    name = "azahar"
    dependencySubstitution { substitute(module("org.azahar_emu:app")).using(project(":app")) }
}

// :core-retroarch (libretro host). Local RetroArch build (retroarch-src, with the nebulos JNI bridge patch) as a composite build.
if (want("retroarch")) include(":core-retroarch")
if (want("retroarch")) includeBuild("../retroarch-src/pkg/android/phoenix") {
    name = "retroarch"
    dependencySubstitution { substitute(module("com.retroarch:phoenix")).using(project(":")) }
}

// :core-primehack (GameCube/Wii, Metroid Prime trilogy). PrimeHack (shiiion/dolphin) via a local Nebulos-patched clone
// (../primehack-romcore-src; made by core-primehack/tools/relocate_primehack.py + core-primehack/patches). Module coordinates
// nebulos.primehack:app deliberately differ from org.dolphinemu:app so :core-dolphin can substitute its own.
if (want("primehack")) include(":core-primehack")
if (want("primehack")) includeBuild("../primehack-romcore-src/Source/Android") {
    name = "primehack"
    dependencySubstitution { substitute(module("nebulos.primehack:app")).using(project(":app")) }
}

// :core-dusklight (GameCube, The Legend of Zelda: Twilight Princess ONLY). Dusklight (CC0-1.0, decomp-based native port)
// from ../dusklight-src (local branch `nebulos-local`, never pushed): its platforms/android module is a library
// consumed as a composite build; native lib libdusklight_main.so, SDL3 Java package dev.twilitrealm.dusksdl.
// Native build: see core-dusklight/README-dusklight.md (cmake --preset android-arm64 in ../dusklight-src, NDK 29).
if (want("dusklight")) include(":core-dusklight")
if (want("dusklight")) includeBuild("../dusklight-src/platforms/android") {
    name = "dusklight"
    dependencySubstitution { substitute(module("dev.twilitrealm:app")).using(project(":app")) }
}

// :core-jak (PS2, Jak and Daxter trilogy). OpenGOAL native port from ../jak-android-src (local branch `android-port`, never pushed);
// native libs are produced by core-jak/native/build.sh (NDK 27). See core-jak/README-jak.md.
if (want("jak")) include(":core-jak")

// :core-sotc (PS2, Shadow of the Colossus USA only). Celosia (GPL-3.0; static recompilation + native runtime with a GLES 3.2 renderer)
// from ../celosia-src (local branch `nebulos-android`, never pushed: its origin is the upstream project); libps2EntryRunner.so is
// produced by core-sotc/native/build.sh (NDK 27). See core-sotc/README-sotc.md.
if (want("sotc")) include(":core-sotc")

// :core-shipwright (N64, The Legend of Zelda: Ocarina of Time ONLY). Ship of Harkinian (decomp-based native port) through the community
// Android fork please-be-nice/Shipwright-android, cloned to ../shipwright-src (local branch `nebulos-local`, never pushed): its Android
// project is a library consumed as a composite build; native libs libsoh.so + libSDL2.so, SDL2 Java package org.libsdl.appsoh.
// Build notes: core-shipwright/README-shipwright.md (soh.o2r must exist in shipwright-src/Android/app/src/main/assets).
if (want("shipwright")) include(":core-shipwright")
if (want("shipwright")) includeBuild("../shipwright-src/Android") {
    name = "shipwright"
    dependencySubstitution { substitute(module("com.dishii:app")).using(project(":app")) }
}

// :core-twoship (N64, The Legend of Zelda: Majora's Mask ONLY). 2 Ship 2 Harkinian (decomp-based native port) through the community
// Android fork linkzenic/2ship2harkinian-Android (v5.0.1-android.3), cloned to ../twoship-src (local branch `nebulos-local`, never
// pushed): its Android project is a library consumed as a composite build; native libs lib2ship.so + libSDL2twoship.so, SDL2 Java
// package org.libsdl.apptwoship (all distinct from :core-shipwright's, so both live in one APK).
// Build notes: core-twoship/README-twoship.md (2ship.o2r must exist in twoship-src/Android/app/src/main/assets, vcpkg deps in
// twoship-src/build/vcpkg).
if (want("twoship")) include(":core-twoship")
if (want("twoship")) includeBuild("../twoship-src/Android") {
    name = "twoship"
    dependencySubstitution { substitute(module("com.twoshipfork:app")).using(project(":app")) }
}

// :core-wwhd (Wii U: The Wind Waker HD only). Native runtime from ../wwhd-src (CMake, local branch `nebulos`), no game code in the library;
// the game is translated on the device from the user's own .wua. See core-wwhd/README-wwhd.md.
if (want("wwhd")) include(":core-wwhd")

// :core-darkcloud (PS2, Dark Cloud (the first game) only). Chronicle (the decomp + native SDL3/Vulkan port) from ../Chronicle (local branch
// `nebulos-local`, never pushed); its CMake build runs from this module, SDL3 static from recomp-common/build_sdl_static.sh. See core-darkcloud/README-darkcloud.md.
if (want("darkcloud")) include(":recomp-common", ":core-darkcloud")

// :core-darkchronicle (PS2, Dark Cloud 2 / Dark Chronicle, PAL SCES-51190 only). ChronicleTwo (the PAL decomp + native SDL3/Vulkan port) from ../ChronicleTwo (local
// branch `nebulos-local`, never pushed). Its native library is built outside Gradle by core-darkchronicle/build_native.sh (CMake + Cargo). See core-darkchronicle/README-darkchronicle.md.
if (want("darkchronicle")) include(":recomp-common", ":core-darkchronicle")

// :core-ico (PS2, ICO). ico-pc (the ICO decomp + native SDL3/Vulkan port, MIT) from ../ico-pc (local branch `nebulos-local`, never pushed); its CMake build runs
// from this module (needs a source-built DXC under ico-pc/tools/toolchain/deps/dxc, see core-ico/README-ico.md), SDL3 static from recomp-common.
if (want("ico")) include(":recomp-common", ":core-ico")

// :core-smo (Switch, Super Mario Odyssey 1.0.0 only): the TOTKDroid runtime (../smorecomp-src, local branch `smo`) with Odyssey Recomp's game support.
if (want("smo")) include(":recomp-common", ":core-smo")

// :core-galaxy (Wii, Super Mario Galaxy revision 0 only): Nebula (GPL-3.0, ../smg-nebula, local commit, never pushed); native libs by ../smg-nebula-hosttools/build_android.sh.
if (want("galaxy")) include(":recomp-common", ":core-galaxy")

// :core-dread (Switch, Metroid Dread 2.1.0 only): the Odyssey runtime (:core-smo) with Dread as its game.
if (want("dread")) include(":recomp-common", ":core-smo", ":core-dread")

// :core-mp4 (Switch, Metroid Prime 4: Beyond 1.1.0 only): the Odyssey runtime (:core-smo) with Prime 4 as its game, its own process, game files and saves.
if (want("mp4")) include(":recomp-common", ":core-smo", ":core-mp4")

// :core-sshd (Switch, The Legend of Zelda: Skyward Sword HD 1.0.1 only): the Odyssey runtime (:core-smo) with Skyward Sword HD as its game, its own process, game files and saves.
if (want("sshd")) include(":recomp-common", ":core-smo", ":core-sshd")

// :core-wonder (Switch, Super Mario Bros. Wonder 1.0.0 only): the Odyssey runtime (:core-smo) with Wonder as its game, its own process, game files and saves.
if (want("wonder")) include(":recomp-common", ":core-smo", ":core-wonder")

// :core-sunshine (GameCube, Super Mario Sunshine GMSE01 only): the SMS PC port (../sms-src/sms-android/sms-port, local checkout, never pushed), built by CMake from the module.
if (want("sunshine")) include(":recomp-common", ":core-sunshine")

// :core-sm64 (Nintendo 64, Super Mario 64 US/JP ROM): Ghostship (HarbourMasters, MIT; ../sm64-src, local branch nebulos-local, never pushed); native libs by ../sm64-src/nebulos/build_native.sh.
if (want("sm64")) include(":recomp-common", ":core-sm64")

// :core-smg2 (Wii, Super Mario Galaxy 2 USA SB4E01): Astral Italian (CC0 project code), work copy ../astral-src (local branch nebulos-android, never pushed); native libs by
// ../smg2-research/build_lib.sh (after ../smg2-research/android_configure.sh). See core-smg2/README-smg2.md.
if (want("smg2")) include(":recomp-common", ":core-smg2")

// :core-echoes (GameCube, Metroid Prime 2 Echoes G2ME01 / G2MP01 + Trilogy R3ME01 / R3MP01): the Echoes native port, work copy ../prime-research/echoes-core-src (never published: personal use only);
// native libs by ../prime-research/echoes-core-src/build_native.sh (after ./rename_sdl.sh).
if (want("echoes")) include(":recomp-common", ":core-echoes")

// :core-prime1 (GameCube, Metroid Prime GM8E01 / GM8P01 + Trilogy R3ME01 / R3MP01): the Metroid Prime 1 native port, work copy ../prime-research/mp1-core-src (never published: personal use only);
// native libs by ../prime-research/mp1-core-src/build_native.sh (after ./rename_sdl.sh).
if (want("prime1")) include(":recomp-common", ":core-prime1")

// :recomp-common + :core-totk (Switch, Tears of the Kingdom only). TOTKDroid (MIT, (c) Peiikai / mamcjr) from ../totkdroid-src (local commits, never pushed):
// its Java glue is compiled into :core-totk, its runtime built with CMake into libtotk_main.so (SDL3 static, Java package com.noryan.recompsdl in
// :recomp-common). Prerequisites: ../totkdroid-src/android/deps/build_deps.sh (+ build_ffmpeg_mac.sh) and recomp-common/build_sdl_static.sh.
if (want("botw")) include(":recomp-common", ":core-botw")   // BOTWRecompAndroid (../botwrecomp-src, branch nebulos-local), same layout as :core-totk
if (want("totk")) include(":recomp-common", ":core-totk")

// :core-sm3dw (Switch, Super Mario 3D World + Bowser's Fury, update v65536 or the base 1.0.0): the Odyssey runtime (:core-smo) with 3D World as its game, its own process, game files and saves.
if (want("sm3dw")) include(":recomp-common", ":core-smo", ":core-sm3dw")

// :core-las (Switch, The Legend of Zelda: Link's Awakening, base 1.0.0 or the 1.0.1/1.1.0 update): the Odyssey runtime (:core-smo) with Link's Awakening as its game, its own process, game files and saves.
if (want("las")) include(":recomp-common", ":core-smo", ":core-las")

// :core-eow (Switch, The Legend of Zelda: Echoes of Wisdom 1.0.0): the Odyssey runtime (:core-smo) with Echoes of Wisdom as its game, its own process, game files and saves.
if (want("eow")) include(":recomp-common", ":core-smo", ":core-eow")

// :core-zelda3 (Super Nintendo, The Legend of Zelda: A Link to the Past US ROM): zelda3 (snesrev, MIT; ../zelda3-src, local branch nebulos-local, never pushed), built by CMake from the module.
if (want("zelda3")) include(":recomp-common", ":core-zelda3")

// :core-supermetroid (Super Nintendo, Super Metroid Japan/USA ROM): the snesrev/sm decompilation (MIT; ../sm-snes-src, local branch nebulos-local, never pushed), built by CMake from the module.
if (want("supermetroid")) include(":recomp-common", ":core-supermetroid")

// :core-smw (Super Nintendo, Super Mario World US ROM): smw (snesrev, MIT; ../smw-src, local branch nebulos-local, never pushed), built by CMake from the module.
if (want("smw")) include(":recomp-common", ":core-smw")

// :core-zelda1 (NES, The Legend of Zelda): LegendOfZeldaNESRecomp (../zelda1-src, local branch nebulos-local, never pushed); its library holds code recompiled from the
// user's ROM, so it is left out of public releases.
if (want("zelda1")) include(":recomp-common", ":core-zelda1")

// :core-smb1 (NES, Super Mario Bros.): SuperMarioBrosNESRecomp (../smb1-src, local branch nebulos-local, never pushed); like zelda1 its library holds code recompiled
// from the user's ROM, so it is left out of public releases.
if (want("smb1")) include(":recomp-common", ":core-smb1")

// :core-albw (3DS, A Link Between Worlds): starts the native port's own app (org.albw.port, built from ../albw-src); no game code here.
if (want("albw")) include(":core-albw")

// :core-msr (3DS, Metroid: Samus Returns): starts the native port's own app (io.github.gminustwo.msrnative, built from ../msr-src); no game code here.
if (want("msr")) include(":core-msr")

// :core-mzm / :core-mfusion (GBA, Metroid: Zero Mission / Fusion): native ports of the decompilations (../mzm-src, ../mf-src, local branch
// nebulos-local, never pushed). No game data in them; read from the user's ROM at run time.
if (want("mzm")) include(":recomp-common", ":core-mzm")
if (want("mfusion")) include(":recomp-common", ":core-mfusion")

// :core-nsmbu (Switch, New Super Mario Bros. U Deluxe, 32-bit): the port in ../nsmbud-research/trial32 (local, never published: the shared Switch runtime
// built for armv7); no game code in it. Its 32-bit program is built outside Gradle first (trial32/build.sh). See core-nsmbu/README-nsmbu.md.
if (want("nsmbu")) include(":recomp-common", ":core-smo", ":core-nsmbu")

// :core-otherm (Wii, Metroid: Other M): gminustwo/otherm-recomp from ../otherm-src (local, never published: the library holds the game's recompiled code).
// Build the library first: otherm-src/tools/build-nebulos.sh. See core-otherm/README-otherm.md.
if (want("otherm")) include(":recomp-common", ":core-otherm")
