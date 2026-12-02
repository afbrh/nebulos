package com.noryan.nebulos.core.st

import java.security.MessageDigest

/** Which Spirit Tracks dumps the recompiler knows (st-src common/src/known_roms.cpp), and making the user's own copy match one. */
object StRom {
    /** SHA-1 -> recompiler config (frontend/config): bkie = USA 1.0, bkip / bkip1 = Europe revision 0 / 1. */
    val KNOWN = mapOf(
        "1f0921b5e99db9d92d24710f1b004e4f3c997b73" to "bkie",    // USA 1.0
        "6a63d88702c34da626e273dfca4931d52ac4551b" to "bkie",    // USA 1.0, D-pad patch
        "6896c1db2b3a725cb991f711a875fc2228b7620e" to "bkie",    // USA 1.0, D-pad + QoL patch
        "9e99cc803a14ce038eb908db585431f8254f09ee" to "bkip",    // Europe
        "dcb221a89acb894503a461c2c7d4cfdad9a06b68" to "bkip1",   // Europe, revision 1 (several dumps)
        "b9096f46e9163750a9e3f6c2fc0758e6094b6135" to "bkip1",
        "b0288a880498c12508e53f4373085eb88955e14b" to "bkip1",
        "4efbff9a263fe622f3f7e7cfb7bea8046b86e57d" to "bkip1",
        "52d7f22255d5d86fc40d3a43c7de969e0365ff7d" to "bkip1",
    )
    /**
     * The cartridge area between the header and the secure area holds no program data; some dumping tools keep the console's tables there where the
     * listed dumps have zeros.
     */
    const val UNUSED_FROM = 0x200
    const val UNUSED_TO = 0x4000

    class Match(val config: String, val sha1: String, val cleared: Boolean) {
        /** The name of the game's own copy of the ROM and of its save: the game code, without the revision. */
        val code: String get() = config.take(4)
    }

    fun sha1(b: ByteArray): String = MessageDigest.getInstance("SHA-1").digest(b).joinToString("") { "%02x".format(it) }

    /**
     * The known dump [rom] is, or null. When only the unused area differs, it is zeroed IN [rom] (the caller's copy of the file; the file itself is
     * never changed) and [Match.cleared] is true.
     */
    fun match(rom: ByteArray, known: Map<String, String> = KNOWN): Match? {
        val first = sha1(rom)
        known[first]?.let { return Match(it, first, false) }
        if (rom.size < UNUSED_TO) return null
        val kept = rom.copyOfRange(UNUSED_FROM, UNUSED_TO)
        rom.fill(0, UNUSED_FROM, UNUSED_TO)
        val second = sha1(rom)
        known[second]?.let { return Match(it, second, true) }
        kept.copyInto(rom, UNUSED_FROM)
        return null
    }

    /** What to tell the user about a dump that is not listed: its header says which release it is (game code at 0x0C, revision at 0x1E). */
    fun refusal(rom: ByteArray): String {
        val usa11 = rom.size > 0x1E && String(rom, 0x0C, 4, Charsets.US_ASCII) == "BKIE" && rom[0x1E].toInt() == 1
        val what = if (usa11) "This is the USA 1.1 release of Spirit Tracks, which the port cannot use."
        else "This is not a supported dump of Spirit Tracks."
        return "$what\n\nThe port needs the USA 1.0 release (clean, or with the D-pad patch) or a European one."
    }
}
