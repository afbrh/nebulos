package com.noryan.nebulos.core.albw

import java.io.File
import java.io.RandomAccessFile

/** The game the port's library was built from: the US release (product code CTR-P-BZLE) as a cartridge image. */
object AlbwRom {
    const val PRODUCT = "CTR-P-BZLE"

    const val REFUSAL =
        "This is not a supported ROM.\n\nThe port needs a decrypted copy of the US release of A Link Between Worlds (.cci or .3ds)."

    /** The product code of a cartridge image's first partition; null when the file is not one. */
    fun productCode(file: File): String? = runCatching {
        RandomAccessFile(file, "r").use { f ->
            fun text(at: Long, n: Int): String = ByteArray(n).also { f.seek(at); f.readFully(it) }.toString(Charsets.US_ASCII)
            if (text(0x100, 4) != "NCSD") return null
            val b = ByteArray(4).also { f.seek(0x120); f.readFully(it) }
            val start = (0..3).fold(0L) { n, i -> n or ((b[i].toLong() and 0xff) shl (8 * i)) } * 0x200
            if (text(start + 0x100, 4) != "NCCH") return null
            text(start + 0x150, PRODUCT.length)
        }
    }.getOrNull()
}
