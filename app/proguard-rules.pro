# Cores are registered reflectively by name (CoreBootstrap).
-keep class com.noryan.nebulos.core.** { *; }
-keep class com.noryan.nebulos.api.** { *; }
-keep class com.noryan.nebulos.NebulosApp { *; }
-keepclasseswithmembernames class * { native <methods>; }
-dontwarn **
-ignorewarnings
# Azahar's SettingsFile reads/writes config.ini through ini4j, which instantiates its parser/handlers reflectively
# (org.ini4j.spi.IniParser/IniBuilder/... via ServiceFinder + META-INF services). R8 stripping them silently dropped
# every Nebulos default (GL/4x/dual display).
-keep class org.ini4j.** { *; }
-keepclassmembers class * implements org.ini4j.spi.* { <init>(...); }
# libwwhd.so looks up Native's static reverse-call methods and registers its natives by exact name in JNI_OnLoad.
-keep class org.wwhdrecomp.app.Native { *; }
-keep class org.wwhdrecomp.app.Native$Host { *; }

# The embedded engines are reached from native code (JNI FindClass/GetMethodID by exact name) and through reflection / Hilt / manifest
# class names. R8 in the release build renamed or removed them (DS: ClassNotFoundException me.magnum.melonds.MelonDSApplication;
# Azahar / Eden: SIGABRT looking up DiskShaderCacheProgress$LoadCallbackStage). Debug builds kept the names, which hid it.
# Keep every engine package whole (APK size is dominated by the native libraries, so this costs little).
-keep class me.magnum.** { *; }
-keep class org.citra.** { *; }
-keep class org.yuzu.** { *; }
-keep class com.noryan.lichii.** { *; }
-keep class org.libsdl.** { *; }
-keep class org.dolphinemu.** { *; }
-keep class com.armsx2.** { *; }
-keep class com.retroarch.** { *; }
-keep class dev.twilitrealm.** { *; }
-keep class dev.encounter.** { *; }
-keep class com.dishii.** { *; }   # Ship of Harkinian (core-shipwright): JNI looks these up by name
-keep class com.twoshipfork.** { *; }   # 2 Ship 2 Harkinian (core-twoship)
-keep class org.wwhdrecomp.** { *; }
-keep class com.botwrecompandroid.** { *; }
-keep class com.totkrecompandroid.** { *; }
-keep class com.noryan.recompsdl.** { *; }
# Looked up by name from native code (FindClass), with no Java reference R8 could see: Eden's initJvm asks for kotlin/Pair.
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
-keep class com.noryan.nebulos.core.mp4.** { *; }
-keep class com.noryan.nebulos.core.sm3dw.** { *; }
-keep class com.noryan.nebulos.core.las.** { *; }
-keep class com.noryan.nebulos.core.eow.** { *; }
-keep class com.noryan.nebulos.core.wonder.** { *; }
-keep class com.noryan.nebulos.core.sshd.** { *; }

-keep class org.metroidprime2.port.** { *; }
-keep class dev.echoes.** { *; }
-keep class dev.encounter.aurora.** { *; }
-keep class com.noryan.nebulos.core.echoes.** { *; }

-keep class org.metroidprime.port.** { *; }
-keep class dev.prime1.** { *; }
-keep class com.noryan.nebulos.core.prime1.** { *; }
-keep class com.noryan.nebulos.core.sm64.** { *; }   # incl. the renamed SDL2 Java glue (JNI looks these classes up by name)
-keep class com.noryan.nebulos.core.zelda3.** { *; }   # incl. the renamed SDL2 Java glue
-keep class com.noryan.nebulos.core.supermetroid.** { *; }   # incl. the renamed SDL2 Java glue
-keep class com.noryan.nebulos.core.smw.** { *; }   # incl. the renamed SDL2 Java glue
-keep class com.noryan.nebulos.core.zelda1.** { *; }   # incl. the renamed SDL2 Java glue
-keep class com.noryan.nebulos.core.smb1.** { *; }   # incl. the renamed SDL2 Java glue
-keep class com.noryan.nebulos.core.albw.** { *; }
-keep class com.noryan.nebulos.core.msr.** { *; }
-keep class com.noryan.nebulos.core.mzm.** { *; }
-keep class com.noryan.nebulos.core.mfusion.** { *; }
-keep class com.noryan.nebulos.core.otherm.** { *; }   # JNI names, and methods the game calls by name
-keep class com.noryan.nebulos.core.nsmbu.** { *; }   # JNI names, and methods the host library calls
-keep class com.noryan.nebulos.recomp.GbaPort** { *; }   # JNI names in the ports' libraries

-keep class com.noryan.nebulos.core.darkchronicle.** { *; }

# :core-smg2 (renamed SDL3 / Aurora Java glue: JNI looks these classes up by name)
-keep class dev.smg2.** { *; }
-keep class com.noryan.nebulos.core.smg2.** { *; }
