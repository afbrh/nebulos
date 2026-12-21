pluginManagement { repositories { google(); mavenCentral(); gradlePluginPortal() } }
dependencyResolutionManagement { repositories { google(); mavenCentral() } }
rootProject.name = "Nebulos"
include(":app", ":nebulos-api", ":shared")

// -Pnebulos.cores=azahar (or azahar,ph ...) includes only those cores; without it every core is included. Needed when only some of the
// sibling *-src checkouts exist. app/build.gradle.kts reads the same property to link the matching modules.
val wantedCores = providers.gradleProperty("nebulos.cores").orNull?.split(",")?.map { it.trim() }
// Parked cores: the code stays in the tree but they are left out of the app (their games run emulated). Built only when named in
// -Pnebulos.cores; to bring one back, remove it here and add its id to CoreBootstrap.CORE_IDS.
// mm3d (Majora ReMasked fork) parked 2026-12-11: Azahar is back (it runs Tri Force Heroes); both use org.citra.citra_emu + libcitra-android.so, so they cannot coexist.
val parkedCores = setOf("mm3d")
fun want(id: String) = if (wantedCores == null) id !in parkedCores else id in wantedCores
// Each core agent adds its own line here when its module first builds:

// :core-dolphin (GameCube/Wii). Mainline Dolphin: native code from ../dolphin-src (CMake, branch `nebulos`),
// Java layer package-relocated into this module. See core-dolphin/README-dolphin.md.
if (want("dolphin")) include(":core-dolphin")

// :core-watermelonds (Nintendo DS/DSi). WatermelonDS (melonDS-android fork) consumed as a composite build; its :app is a library.
// Local patches (NebulosBridge seam, JDK17/arm64-only) live in ../watermelonds-src (local commits, never pushed upstream).
if (want("watermelonds")) include(":core-watermelonds")
if (want("watermelonds")) includeBuild("../watermelonds-src") {
    name = "watermelonds"
    dependencySubstitution { substitute(module("me.magnum:app")).using(project(":app")) }
}

// :core-azahar (3DS). Azahar (Citra lineage, GPL-2.0-only): ../azahar-src/src/android (:app already a library) as a composite build.
if (want("azahar")) include(":core-azahar")
if (want("azahar")) includeBuild("../azahar-src/src/android") {
    name = "azahar"
    dependencySubstitution { substitute(module("org.azahar_emu:app")).using(project(":app")) }
}

// :core-mm3d (3DS, Majora's Mask 3D). Majora ReMasked (OTPR26 DekUI fork of Azahar, GPL-2.0-or-later) from ../mm3d-src (local branch
// `nebulos-core`, never pushed): src/android :app is a library (Qt + Chaquopy + native). Build properties live in that build's gradle.properties.
if (want("mm3d")) include(":core-mm3d")
if (want("mm3d")) includeBuild("../mm3d-src/src/android") {
    name = "mm3d"
    dependencySubstitution { substitute(module("io.github.otpr26:mm3d-app")).using(project(":app")) }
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

// :core-gow (PS2, God of War USA only). KIexster/god-of-war-recomp (GPL-3.0; PS2Recomp static recompilation + native runtime, GS renderer ported to GLES 3.2) from ../gowport-work
// (never pushed). Library built by core-gow/native/build.sh, game code compiled by the Mac builder from the player's disc. See core-gow/README-gow.md.
if (want("gow")) include(":core-gow")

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

// :core-sly (PS2: the Sly Cooper trilogy via SafeHouse, ../safehouse-src, local only, no license file). Sources and libraries are staged by core-sly/stage.py. See core-sly/README-sly.md.
if (want("sly")) include(":recomp-common", ":core-sly")

// :core-ico (PS2, ICO). ico-pc (the ICO decomp + native SDL3/Vulkan port, MIT) from ../ico-pc (local branch `nebulos-local`, never pushed); its CMake build runs
// from this module (needs a source-built DXC under ico-pc/tools/toolchain/deps/dxc, see core-ico/README-ico.md), SDL3 static from recomp-common.
if (want("ico")) include(":recomp-common", ":core-ico")

// :core-smo (Switch, Super Mario Odyssey 1.0.0 only): the TOTKDroid runtime (../smorecomp-src, local branch `smo`) with Odyssey Recomp's game support.
if (want("smo")) include(":recomp-common", ":core-smo")

// :core-galaxy (Wii, Super Mario Galaxy revision 0 only): Nebula (GPL-3.0, ../smg-nebula, local commit, never pushed); native libs by ../smg-nebula-hosttools/build_android.sh.
if (want("galaxy")) include(":recomp-common", ":core-galaxy")

// :core-dread (Switch, Metroid Dread 2.1.0 only): the Odyssey runtime (:core-smo) with Dread as its game.
if (want("dread")) include(":recomp-common", ":core-smo", ":core-dread")

// :core-mpr (Switch, Metroid Prime Remastered 1.0.0 only): PrimeRecomp (MIT; ../primerecomp-src, local branch nebulos-local, never pushed); its runtime is a :core-smo CMake target.
if (want("mpr")) include(":recomp-common", ":core-smo", ":core-mpr")

// :core-mp4 (Switch, Metroid Prime 4: Beyond 1.1.0 only): the Odyssey runtime (:core-smo) with Prime 4 as its game, its own process, game files and saves.
if (want("mp4")) include(":recomp-common", ":core-smo", ":core-mp4")

// :core-sshd (Switch, The Legend of Zelda: Skyward Sword HD 1.0.1 only): the Odyssey runtime (:core-smo) with Skyward Sword HD as its game, its own process, game files and saves.
if (want("sshd")) include(":recomp-common", ":core-smo", ":core-sshd")
// :core-swsh (Switch, Pokemon Shield 1.3.2): the Odyssey runtime (:core-smo) with Shield as its game (build id a16802625e7826bf), own process, game files and saves.
if (want("swsh")) include(":recomp-common", ":core-smo", ":core-swsh")

// :core-wonder (Switch, Super Mario Bros. Wonder 1.0.0 only): the Odyssey runtime (:core-smo) with Wonder as its game, its own process, game files and saves.
if (want("wonder")) include(":recomp-common", ":core-smo", ":core-wonder")

// :core-sunshine (GameCube, Super Mario Sunshine GMSE01 only): the SMS PC port (../sms-src/sms-android/sms-port, local checkout, never pushed), built by CMake from the module.
if (want("sunshine")) include(":recomp-common", ":core-sunshine")

// :core-sm64 (Nintendo 64, Super Mario 64 US/JP ROM): Ghostship (HarbourMasters, MIT; ../sm64-src, local branch nebulos-local, never pushed); native libs by ../sm64-src/nebulos/build_native.sh.
if (want("sm64")) include(":recomp-common", ":core-sm64")

// :core-smg2 (Wii, Super Mario Galaxy 2 USA SB4E01): Astral Italian (CC0 project code), work copy ../astral-src (local branch nebulos-android, never pushed); native libs by
// ../smg2-research/build_lib.sh (after ../smg2-research/android_configure.sh). See core-smg2/README-smg2.md.
if (want("smg2")) include(":recomp-common", ":core-smg2")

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

// :core-metroid1 (NES, Metroid): MetroidNESRecomp (../metroid1-src, local branch nebulos-local, never pushed); its library holds code recompiled from the user's ROM,
// so it is left out of public releases.
if (want("metroid1")) include(":recomp-common", ":core-metroid1")

// :core-smb1 (NES, Super Mario Bros.): SuperMarioBrosNESRecomp (../smb1-src, local branch nebulos-local, never pushed); like zelda1 its library holds code recompiled
// from the user's ROM, so it is left out of public releases.
if (want("smb1")) include(":recomp-common", ":core-smb1")

// :core-albw (3DS, A Link Between Worlds): the 32-bit native port (../albw-src, local branch nebulos-local, never pushed) run as a program inside Nebulos; no game code here.
if (want("albw")) include(":recomp-common", ":core-albw")

// :core-msr (3DS, Metroid: Samus Returns): the native port (../msr-src, local branch nebulos-local, never pushed); no game code here.
if (want("msr")) include(":recomp-common", ":core-msr")

// :core-mzm / :core-mfusion (GBA, Metroid: Zero Mission / Fusion): native ports of the decompilations (../mzm-src, ../mf-src, local branch
// nebulos-local, never pushed). No game data in them; read from the user's ROM at run time.
if (want("mzm")) include(":recomp-common", ":core-mzm")
if (want("mfusion")) include(":recomp-common", ":core-mfusion")
// :core-fsw (GBA, Four Swords): Pedestal (../pedestal-src, local, never published; the library holds code recompiled from the ROM). Library built on the Mac.
if (want("fsw")) include(":recomp-common", ":core-fsw")

// :core-nsmbu (Switch, New Super Mario Bros. U Deluxe, 32-bit): the port in ../nsmbud-research/trial32 (local, never published: the shared Switch runtime
// built for armv7); no game code in it. Its 32-bit program is built outside Gradle first (trial32/build.sh). See core-nsmbu/README-nsmbu.md.
if (want("nsmbu")) include(":recomp-common", ":core-smo", ":core-nsmbu")

// :core-otherm (Wii, Metroid: Other M): gminustwo/otherm-recomp from ../otherm-src (local, never published: the library holds the game's recompiled code).
// Build the library first: otherm-src/tools/build-nebulos.sh. See core-otherm/README-otherm.md.
if (want("otherm")) include(":recomp-common", ":core-otherm")

// :core-nsmbw (Wii, New Super Mario Bros. Wii USA rev 2): the NSMBW static recompilation (./nsmbw-src). The library holds the recompiled game:
// build it first with nsmbw-src/build_android.sh + stage.sh. See core-nsmbw/README-nsmbw.md.
if (want("nsmbw")) include(":recomp-common", ":core-nsmbw")

// :core-ph (Nintendo DS, The Legend of Zelda: Phantom Hourglass): phantom-hourglass-recomp (../ph-src, local branch nebulos-local, never pushed), built by CMake
// from the module. No game code in the app: the game is built on the device from the user's ROM. See core-ph/README-ph.md.
if (want("ph")) include(":recomp-common", ":core-ph")

// :core-st (Nintendo DS, The Legend of Zelda: Spirit Tracks): spirit-tracks-recomp (../st-src, local branch nebulos-local, never pushed), built by CMake
// from the module. No game code in the app: the game is built on the device from the user's ROM. See core-st/README-st.md.
if (want("st")) include(":recomp-common", ":core-st")

// :core-oracles (Game Boy Color, Oracle of Ages and Oracle of Seasons): oracles-decomp (../oracles-src, local branch nebulos-local, never pushed), built by
// CMake from the module. No game data in the app: the port reads it from the user's ROM. See core-oracles/README-oracles.md.
if (want("oracles")) include(":recomp-common", ":core-oracles")

// :core-tmc (Game Boy Advance, The Minish Cap): MinishCapRecomp + gbarecomp (../minish-src, local branch nebulos-local, never pushed), built by CMake
// from the module. No game code in the app: the device recompiles the user's ROM. See core-tmc/README-tmc.md.
if (want("tmc")) include(":recomp-common", ":core-tmc")

// :core-emerald (Game Boy Advance, Pokemon Emerald): EmeraldRecomp + gbarecomp (../emerald-src, local branch nebulos-local, never pushed), built by CMake
// from the module. No game code in the app: the device recompiles the user's ROM. See core-emerald/README-emerald.md.
if (want("emerald")) include(":recomp-common", ":core-emerald")
// :core-ruby / :core-firered (Game Boy Advance, Pokemon Ruby rev1 / FireRed rev0, US): mstan's RubySapphireRecomp / FireRedLeafGreenRecomp on the gbarecomp engine
// (../ruby-src, ../firered-src, local branches, never pushed). No game code in the app; the Mac builder makes the library. See core-ruby/README-ruby.md.
if (want("ruby")) include(":recomp-common", ":core-ruby")
if (want("firered")) include(":recomp-common", ":core-firered")

// :core-gb (Game Boy / Game Boy Color: Pokemon Red/Blue/Yellow/Gold/Silver/Crystal, Super Mario Land 1 and 2, Link's Awakening DX): gb-recompiled from
// ../gbrecomp-src (local branch nebulos-local, never pushed). Java/Kotlin only: each game's library is made on the player's Mac. See core-gb/README-gb.md.
if (want("gb")) include(":recomp-common", ":core-gb")

// :core-smb3 (NES, Super Mario Bros. 3): NESRecomp's cycle runtime (the engine in ../smb1-src, ../smb3-src for the rest; local, never pushed). The game library is made on
// the player's Mac (smb3-src/nebulos/android). See core-smb3 sources.
if (want("smb3")) include(":recomp-common", ":core-smb3")

// :core-zelda2 (NES, Zelda II): NESRecomp's cycle runtime (../zelda2-src, local branch nebulos-local, never pushed), built by CMake from the module.
// No game code in the app: the device recompiles the user's ROM. See core-zelda2/README-zelda2.md.
if (want("zelda2")) include(":recomp-common", ":core-zelda2")

// :core-echoes (GameCube, Metroid Prime 2 Echoes G2ME01 / G2MP01): the Echoes native port, work copy ../prime-research/echoes-core-src (holds game code: personal use only, never publish);
// native libs by ../prime-research/echoes-core-src/build_native.sh (after ./rename_sdl.sh).
if (want("echoes")) include(":recomp-common", ":core-echoes")

// :core-corruption (Wii, Metroid Prime 3: Corruption RM3E01): the metroprime3staticrecomp port, workspace ../mp3-src (holds game code: personal use only, never publish);
// translate with ../mp3-research/prepare.sh, build with build_android.sh, then package.sh.
if (want("corruption")) include(":recomp-common", ":core-corruption")

// :core-tphd (Wii U, Twilight Princess HD): source ../tphd-src (holds game code: personal use only, never publish); translate with its tools/recomp,
// build with ../tphd-research/build_android.sh and package.sh.
if (want("tphd")) include(":recomp-common", ":core-tphd")

// :core-longshot (Switch 2, Ocarina of Time): Longshot, source ../longshot-src branch android (holds game code: personal use only, never publish); translate with
// ../longshot-android/lift.sh, build with build.sh and glue/build.sh, then package.sh.
if (want("longshot")) include(":recomp-common", ":core-longshot")

// :core-tww (GameCube, The Wind Waker USA): the zeldaret/tww decompilation as a native port (./ww-src). Build first: ww-src/build_android.sh (strips into ww-src/nebulos-jniLibs).
if (want("tww")) include(":recomp-common", ":core-tww")

// (The old per-game handheld cores core-gb, tmc, emerald, ruby, firered, mzm, mfusion and oracles are no longer linked into the app or registered since 2026-12-21; the modules stay in the tree until the user has tested core-gba.)
// :core-gba (Game Boy / Game Boy Color / Game Boy Advance, every game): mGBA from ../mgba-src (a plain clone of github.com/mgba-emu/mgba) behind gbacore/nb_gba.c.
// The game file is read at run time; nothing is staged. Built by CMake from the module. See docs/ios-duo-plan.md.
if (want("gba") && file("../mgba-src").isDirectory) include(":core-gba")
