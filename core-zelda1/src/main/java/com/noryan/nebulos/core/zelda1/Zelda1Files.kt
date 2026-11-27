package com.noryan.nebulos.core.zelda1

import android.content.Context
import java.io.File
import java.util.zip.CRC32

/** The game's own folder (`files/zelda1`): the runtime's settings file, and the link to the cartridge save. */
object Zelda1Files {
    const val INI = "config.ini"
    const val SAVE = "saves/zelda.sav"

    /** CRC-32 of the cartridge data (after the 16-byte iNES header) of the dumps the build accepts: the compiled one (USA V1.1) and the project's list. */
    private val IMAGES = setOf("eaf7ed72", "3fe272fb", "c452304e", "397b56a6", "75df5631")

    fun dataDir(ctx: Context): File = File(ctx.filesDir, "zelda1").also { it.mkdirs() }

    /** Null when [rom] can be played, else the reason for the user. */
    fun checkRom(rom: File): String? {
        if (!rom.isFile) return "The ROM was not found: ${rom.path}"
        if (rom.length() != 131072L + 16) return wrongRom("${rom.length()} bytes")
        val bytes = rom.readBytes()
        val crc = CRC32().apply { update(bytes, 16, bytes.size - 16) }.value
        val hex = "%08x".format(crc)
        return if (hex in IMAGES) null else wrongRom("checksum $hex")
    }

    private fun wrongRom(detail: String) =
        "This is not a supported ROM.\n\nThe port needs the US release of The Legend of Zelda (.nes). Choose another engine for this game to play other versions.\n\nThis file: $detail"
}
