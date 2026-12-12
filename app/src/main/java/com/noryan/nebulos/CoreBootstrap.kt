package com.noryan.nebulos

import android.util.Log
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry

/**
 * Registers every embedded core. Core modules are looked up by reflection so :app compiles and runs even when
 * some `:core-<id>` modules are absent. Each core is expected to expose either a top-level `register()`
 * (class `com.noryan.nebulos.core.<id>.<Id>CoreKt`) or an `object <Id>Core : CoreDescriptor`.
 */
object CoreBootstrap {
    private const val TAG = "CoreBootstrap"
    val CORE_IDS = listOf("dolphin", "azahar", "watermelonds", "dusklight", "shipwright", "twoship", "wwhd", "jak", "sotc", "gow", "botw", "totk", "darkcloud", "darkchronicle", "ico", "smo", "galaxy", "sunshine", "echoes", "corruption", "tphd", "longshot", "dread", "mp4", "sshd", "swsh", "sm64", "wonder", "sm3dw", "las", "eow", "zelda3", "supermetroid", "smw", "smg2", "zelda1", "smb1", "metroid1", "albw", "msr", "mzm", "mfusion", "fsw", "nsmbu", "otherm", "ph", "mpr", "st", "oracles", "tmc", "emerald", "ruby", "firered", "gb", "smb3", "zelda2", "sly", "nsmbw", "tww")

    private val DISPLAY_CASE = mapOf(
        "watermelonds" to listOf("WatermelonDs", "WatermelonDS", "Watermelonds"),
        "firered" to listOf("FireRed"),
        "wwhd" to listOf("Wwhd"), "botw" to listOf("Botw"), "totk" to listOf("Totk"), "darkcloud" to listOf("DarkCloud"), "darkchronicle" to listOf("DarkChronicle"), "ico" to listOf("Ico"), "smo" to listOf("Smo"), "galaxy" to listOf("Galaxy"), "sunshine" to listOf("Sunshine"), "echoes" to listOf("Echoes"), "corruption" to listOf("Corruption"), "tphd" to listOf("Tphd"), "longshot" to listOf("Longshot"), "dread" to listOf("Dread"), "mp4" to listOf("Mp4"), "sshd" to listOf("Sshd"), "sm64" to listOf("Sm64"), "wonder" to listOf("Wonder"), "smg2" to listOf("Smg2"), "mfusion" to listOf("MFusion"), "nsmbu" to listOf("Nsmbu"), "otherm" to listOf("Otherm")
    )

    /** Name for an engine id when it has no registered descriptor (Settings "NOT INSTALLED" list). */
    fun friendlyName(id: String): String = if (id == "tww") "Wind Waker (decomp port)" else if (id == "nsmbw") "New Super Mario Bros. Wii (recomp)" else if (id == "sly") "Sly Cooper trilogy (SafeHouse)" else if (id == "zelda2") "Zelda II (recomp)" else if (id == "tmc") "Minish Cap (recomp)" else if (id == "emerald") "Pokemon Emerald (recomp)" else if (id == "swsh") "Pokemon Shield (runtime)" else if (id == "ruby") "Pokemon Ruby (recomp)" else if (id == "firered") "Pokemon FireRed (recomp)" else if (id == "gb") "Game Boy games (recomp)" else if (id == "smb3") "Super Mario Bros. 3 (NES recomp)" else if (id == "oracles") "Oracles (native port)" else if (id == "st") "Spirit Tracks (recomp)" else if (id == "mpr") "Metroid Prime Remastered (runtime)" else if (id == "ph") "Phantom Hourglass (recomp)" else if (id == "otherm") "Other M (native port)" else if (id == "smg2") "Super Mario Galaxy 2 (Astral Italian)" else if (id == "wwhd") "Wind Waker HD" else if (id == "botw") "Breath of the Wild (recomp)" else if (id == "totk") "Tears of the Kingdom (recomp)" else if (id == "gow") "God of War (recomp)" else if (id == "darkcloud") "Dark Cloud (Chronicle)" else if (id == "darkchronicle") "Dark Chronicle (ChronicleTwo)" else if (id == "ico") "ICO (ico-pc)" else if (id == "smo") "Super Mario Odyssey (recomp)" else if (id == "galaxy") "Super Mario Galaxy (Nebula)" else if (id == "tphd") "Twilight Princess HD (recomp)" else if (id == "longshot") "Ocarina of Time (Longshot)" else if (id == "corruption") "Metroid Prime 3 (recomp)" else if (id == "echoes") "Metroid Prime 2 Echoes (PC port)" else if (id == "sunshine") "Super Mario Sunshine (PC port)" else if (id == "dread") "Metroid Dread (runtime)" else if (id == "mp4") "Metroid Prime 4 (runtime)" else if (id == "sm3dw") "Super Mario 3D World (runtime)" else if (id == "las") "Link's Awakening (runtime)" else if (id == "eow") "Echoes of Wisdom (runtime)" else if (id == "sshd") "Skyward Sword HD (runtime)" else if (id == "sm64") "Super Mario 64 (Ghostship)" else if (id == "wonder") "Super Mario Bros. Wonder (runtime)" else if (id == "zelda3") "A Link to the Past (zelda3)" else if (id == "supermetroid") "Super Metroid (sm)" else if (id == "smw") "Super Mario World (smw)" else if (id == "zelda1") "The Legend of Zelda (NES recomp)" else if (id == "smb1") "Super Mario Bros. (NES recomp)" else if (id == "albw") "A Link Between Worlds (native port)" else if (id == "msr") "Metroid: Samus Returns (native port)" else if (id == "fsw") "Four Swords (Pedestal recomp)" else if (id == "mzm") "Metroid: Zero Mission (native port)" else if (id == "mfusion") "Metroid Fusion (native port)" else if (id == "nsmbu") "NSMBU Deluxe (native port)" else DISPLAY_CASE[id]?.first() ?: id.replaceFirstChar { it.uppercase() }

    /** ids that were found and registered / ids that failed or are missing, for the Settings screen. */
    val registered = mutableListOf<String>()
    val missing = mutableListOf<String>()

    @Synchronized
    fun registerAll() {
        registered.clear(); missing.clear()
        for (id in CORE_IDS) {
            if (registerOne(id)) registered += id else missing += id
        }
    }

    private fun registerOne(id: String): Boolean {
        val pkg = "com.noryan.nebulos.core.$id"
        val names = (DISPLAY_CASE[id].orEmpty() + id.replaceFirstChar { it.uppercase() }).distinct()
        for (n in names) {
            // 1) top-level register() in <Id>CoreKt (or <Id>Core.register())
            for (cls in listOf("$pkg.${n}CoreKt", "$pkg.${n}Core")) {
                try {
                    val c = Class.forName(cls)
                    val m = c.methods.firstOrNull { it.name == "register" && it.parameterCount == 0 }
                    if (m != null) {
                        val target = if (java.lang.reflect.Modifier.isStatic(m.modifiers)) null else c.getField("INSTANCE").get(null)
                        m.invoke(target)
                        Log.i(TAG, "registered $id via $cls.register()")
                        return true
                    }
                    // 2) Kotlin object implementing CoreDescriptor
                    val inst = runCatching { c.getField("INSTANCE").get(null) }.getOrNull()
                    if (inst is CoreDescriptor) { CoreRegistry.register(inst); Log.i(TAG, "registered $id via $cls.INSTANCE"); return true }
                } catch (_: ClassNotFoundException) {
                } catch (t: Throwable) {
                    Log.w(TAG, "core $id failed to register via $cls", t)
                }
            }
        }
        Log.i(TAG, "core $id not present")
        return false
    }

    /** Best-effort version string: <pkg>.BuildConfig.VERSION_NAME, or a `version` property on the descriptor. */
    fun versionOf(core: CoreDescriptor): String {
        runCatching {
            val m = core.javaClass.methods.firstOrNull { it.name == "getVersion" && it.parameterCount == 0 }
            (m?.invoke(core) as? String)?.takeIf { it != "unknown" }?.let { return it }
        }
        val pkg = "com.noryan.nebulos.core.${core.id}"
        runCatching { return Class.forName("$pkg.BuildConfig").getField("VERSION_NAME").get(null) as String }
        runCatching {
            val p = core.javaClass.name.substringBeforeLast('.')
            return Class.forName("$p.BuildConfig").getField("VERSION_NAME").get(null) as String
        }
        return FALLBACK_VERSION[core.id] ?: "unknown"
    }

    /** Engine revisions of the local source trees the cores are built from (for cores that don't report one). */
    private val FALLBACK_VERSION = mapOf(
        "dolphin" to "Dolphin mainline d57e268 (nebulos patches)",
        "mm3d" to "Majora ReMasked (Azahar fork, nebulos-core)",
        "watermelonds" to "WatermelonDS 0.8.0.rc2",
        "azahar" to "Azahar 6b4e7f2 (nebulos patches)",
        "dusklight" to "Dusklight b245c6b (nebulos patches)",
        "wwhd" to "WindWakerHD-Android-Plus 1.11.1 (nebulos)", "botw" to "BOTWRecompAndroid (nebulos patches)", "totk" to "TOTKDroid (nebulos patches)", "gow" to "god-of-war-recomp (God of War USA, nebulos patches)", "darkcloud" to "Chronicle (Dark Cloud, nebulos patches)", "darkchronicle" to "ChronicleTwo (Dark Chronicle PAL, nebulos patches)", "ico" to "ico-pc (ICO, nebulos patches)", "smo" to "Odyssey Recomp (nebulos patches)", "galaxy" to "Nebula 2.0.0 (Super Mario Galaxy, nebulos patches)", "sunshine" to "SMS PC port (Super Mario Sunshine, nebulos patches)", "echoes" to "Metroid Prime 2 Echoes port 0.12.0 (nebulos patches)", "corruption" to "metroidprime3staticrecomp 0.1.8 (nebulos patches)", "tphd" to "twilight-princess-hd-recomp 1f208ec (nebulos patches)", "longshot" to "Longshot 67efc4d (mac port, nebulos Android)", "dread" to "Dread 2.1.0 on the Odyssey runtime (nebulos patches)", "mp4" to "Prime 4 1.1.0 on the Odyssey runtime (nebulos patches)", "sm3dw" to "3D World v65536 on the Odyssey runtime (nebulos patches)", "las" to "Link's Awakening 1.0.0/1.0.1 on the Odyssey runtime (nebulos patches)", "eow" to "Echoes of Wisdom 1.0.0 on the Odyssey runtime (nebulos patches)", "sshd" to "Skyward Sword HD 1.0.1 on the Odyssey runtime (nebulos patches)", "swsh" to "Pokemon Shield 1.3.2 on the Odyssey runtime (nebulos patches)", "sm64" to "Ghostship 3.0.0 (Super Mario 64, nebulos patches)", "wonder" to "Wonder 1.0.0 on the Odyssey runtime (nebulos patches)", "smg2" to "Astral Italian 5.4.2 (Super Mario Galaxy 2, nebulos patches)", "zelda3" to "zelda3 45a149d (nebulos patches)", "supermetroid" to "sm c4b8c21 (nebulos patches)", "smw" to "smw eae20c6 (nebulos patches)", "zelda1" to "LegendOfZeldaNESRecomp e74111f (nebulos patches)", "metroid1" to "MetroidNESRecomp 0d8e8d3 (nebulos patches)", "smb1" to "SuperMarioBrosNESRecomp de4218f (nebulos patches)", "albw" to "albw-native-android 5598aa9 (US build)", "msr" to "msr2ds 2.3.0 (nebulos patches)", "mzm" to "metroid-zm-recomp b33c9df (nebulos patches)", "fsw" to "Pedestal 9a940d3 on GBARecomp (nebulos host)", "mfusion" to "metroid-fs-recomp 62c52f4 (nebulos patches)", "nsmbu" to "NSMBU Deluxe 32-bit port (nebulos)", "mpr" to "PrimeRecomp 0.1.4 (nebulos patches)", "st" to "spirit-tracks-recomp (nebulos patches)", "oracles" to "oracles-decomp 1.0.13 (nebulos patches)", "tmc" to "MinishCapRecomp 47e8dd5 (nebulos patches)", "emerald" to "EmeraldRecomp 0.1.8 (nebulos patches)", "ruby" to "RubySapphireRecomp (Ruby, nebulos patches)", "firered" to "FireRedLeafGreenRecomp (FireRed, nebulos patches)", "gb" to "gb-recompiled 9150f87 (nebulos patches)" to "BattleShip (Super Smash Bros., nebulos patches)", "smb3" to "NESRecomp (Super Mario Bros. 3, nebulos patches)", "zelda2" to "NESRecomp 1eb733f (nebulos patches)", "sly" to "SafeHouse (Sly Cooper trilogy, nebulos patches)" to "Melee Unlocked (Source Port, nebulos patches)", "nsmbw" to "NSMBWCompiled 0.3.1 (USA rev 2, nebulos Android)", "tww" to "WindWaker-PC (USA GZLE01, nebulos Android)",
        "ph" to "phantom-hourglass-recomp (nebulos patches)",
    )
}
