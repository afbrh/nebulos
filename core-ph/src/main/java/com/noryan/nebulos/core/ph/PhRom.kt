package com.noryan.nebulos.core.ph

import java.security.MessageDigest

/** Which Phantom Hourglass dumps the recompiler knows (ph-src common/src/known_roms.cpp), and making the user's own copy match one. */
object PhRom {
    /** SHA-1 -> game code (the recompiler config and the file names: azee = USA, azep = Europe). */
    val KNOWN = mapOf(
        "4c8f52dd719918bbcd46e73a8bae8628139c1b85" to "azee",   // USA
        "7e0d26d143992f1eee182b24f1abb9e7f038eacf" to "azee",   // USA, D-pad patch
        "8915d99da2dd99bd2c05bc7a79fd2660a5e8ce5e" to "azee",   // USA, button controls patch
        "02be55db55cf254bd064d2b3eb368b92a5b4156d" to "azep",   // Europe
        "8e3bbda6056c47f06fecf1a06d9f144a19283d88" to "azep",   // Europe, D-pad patch
    )
    /**
     * The cartridge area between the header and the secure area holds no program data; some dumping tools keep the console's tables there where the
     * listed dumps have zeros.
     */
    const val UNUSED_FROM = 0x200
    const val UNUSED_TO = 0x4000

    class Match(val code: String, val sha1: String, val cleared: Boolean)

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
}
