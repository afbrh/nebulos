package com.noryan.nebulos.core.smb3

import android.content.Context
import java.io.File
import java.util.zip.CRC32

/** The game's own folder (`files/smb3`): the runtime's settings file. The cartridge has no save memory. */
object Smb3Files {
    const val INI = "config.ini"


    fun dataDir(ctx: Context): File = File(ctx.filesDir, "smb3").also { it.mkdirs() }

    /** Null when [rom] can be played: an iNES file of the MMC3 board with 256 KB of program and 128 KB of graphics. The game library holds the checksum of the exact image it was made from and refuses any other. */
    fun checkRom(rom: File): String? {
        if (!rom.isFile) return "The ROM was not found: ${rom.path}"
        val head = rom.inputStream().use { i -> ByteArray(16).also { i.read(it) } }
        val mapper = ((head[6].toInt() and 0xF0) shr 4) or (head[7].toInt() and 0xF0)
        if (head[0] != 'N'.code.toByte() || head[1] != 'E'.code.toByte() || head[2] != 'S'.code.toByte() || mapper != 4 || head[4].toInt() != 16 || head[5].toInt() != 16)
            return "This is not the supported ROM.\n\nThe port needs the Super Mario Bros. 3 cartridge image (.nes, 256 KB program + 128 KB graphics)."
        return null
    }
}
