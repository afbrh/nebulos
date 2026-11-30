package com.noryan.nebulos.core.zelda2

import java.security.MessageDigest

/** The one ROM the address list was made for: the USA release (the 16-byte iNES header is not part of the checksum). */
object Zelda2Rom {
    const val SIZE = 16L + 128 * 1024 + 128 * 1024
    private const val BODY_SHA1 = "11333adb723a5975e0ecca3aee8f4747aa8d2d26"

    const val REFUSAL =
        "This is not a supported ROM.\n\nThe port needs the US release of Zelda II: The Adventure of Link (.nes). Choose another engine for this game to play other versions."

    fun isSupported(bytes: ByteArray): Boolean {
        if (bytes.size.toLong() != SIZE) return false
        if (bytes[0] != 'N'.code.toByte() || bytes[1] != 'E'.code.toByte() || bytes[2] != 'S'.code.toByte() || bytes[3] != 0x1a.toByte()) return false
        val digest = MessageDigest.getInstance("SHA-1").apply { update(bytes, 16, bytes.size - 16) }.digest()
        return digest.joinToString("") { "%02x".format(it) } == BODY_SHA1
    }
}
