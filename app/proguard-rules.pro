# Cores are registered reflectively by name (CoreBootstrap).
-keep class com.noryan.nebulos.core.** { *; }
-keep class com.noryan.nebulos.api.** { *; }
-keep class com.noryan.nebulos.NebulosApp { *; }
-keepclasseswithmembernames class * { native <methods>; }
-dontwarn **
-ignorewarnings
# libwwhd.so looks up Native's static reverse-call methods and registers its natives by exact name in JNI_OnLoad.
-keep class org.wwhdrecomp.app.Native { *; }
-keep class org.wwhdrecomp.app.Native$Host { *; }

# The embedded engines are reached from native code (JNI FindClass/GetMethodID by exact name) and through reflection / manifest
# class names. R8 in the release build renamed or removed them, which crashed the engine; debug builds kept the names, which hid it.
# Keep every engine package whole (APK size is dominated by the native libraries, so this costs little).
-keep class org.citra.** { *; }
-keep class org.ini4j.** { *; }
-keepclassmembers class * implements org.ini4j.spi.* { <init>(...); }
-keep class org.libsdl.** { *; }
-keep class dev.twilitrealm.** { *; }
-keep class dev.encounter.** { *; }
-keep class com.dishii.** { *; }   # Ship of Harkinian (core-shipwright): JNI looks these up by name
-keep class com.twoshipfork.** { *; }   # 2 Ship 2 Harkinian (core-twoship)
-keep class org.wwhdrecomp.** { *; }
-keep class com.botwrecompandroid.** { *; }
-keep class com.totkrecompandroid.** { *; }
-keep class com.noryan.recompsdl.** { *; }
-keep class com.phrecomp.ph.** { *; }   # :core-ph: its native code binds these by exact name
-keep class com.strecomp.st.** { *; }   # :core-st: the same
-keep class org.oracles.** { *; }   # :core-oracles: the same
-keep class com.noryan.nebulos.core.zelda2.** { *; }   # incl. the renamed SDL2 Java glue
-keep class com.noryan.nebulos.core.tmc.** { *; }
-keep class com.noryan.nebulos.core.gb.** { *; }
-keep class com.noryan.nebulos.core.ssb.** { *; }
-keep class com.noryan.nebulos.core.smb3.** { *; }
-keep class com.noryan.nebulos.core.emerald.** { *; }   # incl. the renamed SDL2 Java glue   # incl. the renamed SDL2 Java glue (JNI looks these classes up by name)
# Looked up by name from native code (FindClass), with no Java reference R8 could see: some native initialisers ask for kotlin/Pair.
-keep class kotlin.Pair { *; }
-keep class androidx.core.util.Pair { *; }

-keep class com.defnf.icopc.** { *; }

-keep class com.smorecompandroid.** { *; }

-keep class dev.nebula.galaxy.** { *; }
-keep class dev.nebula.sdl.** { *; }
-keep class com.noryan.nebulos.core.galaxy.** { *; }
-keep class dev.chasem.sms.** { *; }
-keep class com.noryan.nebulos.core.sunshine.** { *; }
-keep class com.noryan.nebulos.core.dread.** { *; }
-keep class com.noryan.nebulos.core.mpr.** { *; }
-keep class com.noryan.nebulos.core.mp4.** { *; }
-keep class com.noryan.nebulos.core.sm3dw.** { *; }
-keep class com.noryan.nebulos.core.las.** { *; }
-keep class com.noryan.nebulos.core.eow.** { *; }
-keep class com.noryan.nebulos.core.wonder.** { *; }
-keep class com.noryan.nebulos.core.sshd.** { *; }
-keep class com.noryan.nebulos.core.swsh.** { *; }

-keep class com.noryan.nebulos.core.sm64.** { *; }   # incl. the renamed SDL2 Java glue (JNI looks these classes up by name)
-keep class com.noryan.nebulos.core.zelda3.** { *; }   # incl. the renamed SDL2 Java glue
-keep class com.noryan.nebulos.core.supermetroid.** { *; }   # incl. the renamed SDL2 Java glue
-keep class com.noryan.nebulos.core.smw.** { *; }   # incl. the renamed SDL2 Java glue
-keep class com.noryan.nebulos.core.zelda1.** { *; }   # incl. the renamed SDL2 Java glue
-keep class com.noryan.nebulos.core.metroid1.** { *; }   # incl. the renamed SDL2 Java glue
-keep class com.noryan.nebulos.core.smb1.** { *; }   # incl. the renamed SDL2 Java glue
-keep class com.noryan.nebulos.core.albw.** { *; }
-keep class com.noryan.nebulos.core.msr.** { *; }
-keep class com.noryan.nebulos.core.mzm.** { *; }
-keep class com.noryan.nebulos.core.mfusion.** { *; }
-keep class com.noryan.nebulos.core.otherm.** { *; }   # JNI names, and methods the game calls by name
-keep class com.noryan.nebulos.core.nsmbu.** { *; }   # JNI names, and methods the host library calls
-keep class com.noryan.nebulos.recomp.GbaPort** { *; }   # JNI names in the ports' libraries

-keep class com.noryan.nebulos.core.darkchronicle.** { *; }
-keep class com.noryan.nebulos.core.sly.** { *; }
-keep class com.noryan.nebulos.core.melee.** { *; }
-keep class org.meleesdl.app.** { *; }
-keep class org.safehouse.android.** { *; }
-keep class org.slysdl.app.** { *; }

# :core-smg2 (renamed SDL3 / Aurora Java glue: JNI looks these classes up by name)
-keep class dev.smg2.** { *; }
-keep class com.noryan.nebulos.core.smg2.** { *; }

# :core-echoes (the port's Java, and its renamed SDL3 / Aurora glue: JNI looks these classes up by name)
-keep class org.metroidprime2.port.** { *; }
-keep class dev.echoes.** { *; }
-keep class com.noryan.nebulos.core.echoes.** { *; }

# :core-corruption (the renamed SDL3 Java glue: JNI looks these classes up by name)
-keep class dev.corruption.** { *; }
-keep class com.noryan.nebulos.core.corruption.** { *; }

# :core-tphd (the renamed SDL3 Java glue: JNI looks these classes up by name)
-keep class dev.tphd.** { *; }
-keep class com.noryan.nebulos.core.tphd.** { *; }

# :core-longshot (the renamed SDL3 Java glue: JNI looks these classes up by name)
-keep class dev.longshot.** { *; }
-keep class com.noryan.nebulos.core.longshot.** { *; }
-keep class com.noryan.nebulos.core.ruby.** { *; }
-keep class com.noryan.nebulos.core.firered.** { *; }
