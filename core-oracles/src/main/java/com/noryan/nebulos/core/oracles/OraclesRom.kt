package com.noryan.nebulos.core.oracles

import java.security.MessageDigest

/** The dumps the port knows (oracles-src src/platform/app.c, `known`): SHA-1 -> the port's name for that game's folder. */
object OraclesRom {
    val KNOWN = mapOf(
        "880374fb978b18af4aa529e2e32f7ffb4d7dd2f4" to "ages",           // USA, Australia
        "ba1268290fb2b1b70505d2d7b5825fc8a4816a4b" to "seasons",        // USA, Australia
        "9f2dff3c46406839f839a8d535353dfc1e3e8670" to "ages-eu",        // Europe (En,Fr,De,Es,It)
        "360b9408e569ba826212eac1ebea1b09573cb48c" to "seasons-eu",     // Europe (En,Fr,De,Es,It)
    )

    fun sha1(b: ByteArray): String = MessageDigest.getInstance("SHA-1").digest(b).joinToString("") { "%02x".format(it) }

    fun game(rom: ByteArray, known: Map<String, String> = KNOWN): String? = known[sha1(rom)]

    fun title(game: String): String = if (game.startsWith("ages")) "Oracle of Ages" else "Oracle of Seasons"

    const val REFUSAL = "This is not a supported dump of Oracle of Ages or Oracle of Seasons.\n\nThe port needs the USA or the European release, unmodified."
}
