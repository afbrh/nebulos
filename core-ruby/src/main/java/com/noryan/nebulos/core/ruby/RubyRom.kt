package com.noryan.nebulos.core.ruby

import java.security.MessageDigest

/** The one dump the port's address lists are for. */
object RubyRom {
    const val SHA1 = "610b96a9c9a7d03d2bafb655e7560ccff1a6d894"      // USA
    const val SIZE = 16L shl 20

    fun sha1(b: ByteArray): String = MessageDigest.getInstance("SHA-1").digest(b).joinToString("") { "%02x".format(it) }

    fun isSupported(rom: ByteArray, want: String = SHA1): Boolean = sha1(rom) == want

    const val REFUSAL = "This is not a supported dump of Pokemon Ruby.\n\nThe port needs the USA release (.gba), unmodified."
}
