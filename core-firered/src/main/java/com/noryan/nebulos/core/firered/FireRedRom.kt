package com.noryan.nebulos.core.firered

import java.security.MessageDigest

/** The one dump the port's address lists are for. */
object FireRedRom {
    const val SHA1 = "41cb23d8dccc8ebd7c649cd8fbb58eeace6e2fdc"      // USA
    const val SIZE = 16L shl 20

    fun sha1(b: ByteArray): String = MessageDigest.getInstance("SHA-1").digest(b).joinToString("") { "%02x".format(it) }

    fun isSupported(rom: ByteArray, want: String = SHA1): Boolean = sha1(rom) == want

    const val REFUSAL = "This is not a supported dump of Pokemon FireRed.\n\nThe port needs the USA release (.gba), unmodified."
}
