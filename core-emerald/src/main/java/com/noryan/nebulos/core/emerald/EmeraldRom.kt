package com.noryan.nebulos.core.emerald

import java.security.MessageDigest

/** The one dump the port's address lists are for. */
object EmeraldRom {
    const val SHA1 = "f3ae088181bf583e55daf962a92bb46f4f1d07b7"      // USA
    const val SIZE = 16L shl 20

    fun sha1(b: ByteArray): String = MessageDigest.getInstance("SHA-1").digest(b).joinToString("") { "%02x".format(it) }

    fun isSupported(rom: ByteArray, want: String = SHA1): Boolean = sha1(rom) == want

    const val REFUSAL = "This is not a supported dump of Pokemon Emerald.\n\nThe port needs the USA release (.gba), unmodified."
}
