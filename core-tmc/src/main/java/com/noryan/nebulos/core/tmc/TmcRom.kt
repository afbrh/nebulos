package com.noryan.nebulos.core.tmc

import java.security.MessageDigest

/** The one dump the port's address lists are for. */
object TmcRom {
    const val SHA1 = "b4bd50e4131b027c334547b4524e2dbbd4227130"      // USA
    const val SIZE = 16L shl 20

    fun sha1(b: ByteArray): String = MessageDigest.getInstance("SHA-1").digest(b).joinToString("") { "%02x".format(it) }

    fun isSupported(rom: ByteArray, want: String = SHA1): Boolean = sha1(rom) == want

    const val REFUSAL = "This is not a supported dump of The Minish Cap.\n\nThe port needs the USA release (.gba), unmodified."
}
