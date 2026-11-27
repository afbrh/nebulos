package com.noryan.nebulos.core.smb1

import android.content.Context
import java.io.File
import java.util.zip.CRC32

/** The game's own folder (`files/smb1`): the runtime's settings file. The cartridge has no save memory. */
object Smb1Files {
    const val INI = "config.ini"

    /** CRC-32 of the cartridge data (after the 16-byte iNES header) the build was made from: the World / USA release. */
    private const val IMAGE = "d445f698"

    fun dataDir(ctx: Context): File = File(ctx.filesDir, "smb1").also { it.mkdirs() }

    /** Null when [rom] can be played, else the reason for the user. */
    fun checkRom(rom: File): String? {
        if (!rom.isFile) return "The ROM was not found: ${rom.path}"
        if (rom.length() != 40960L + 16) return wrongRom("${rom.length()} bytes")
        val bytes = rom.readBytes()
        val hex = "%08x".format(CRC32().apply { update(bytes, 16, bytes.size - 16) }.value)
        return if (hex == IMAGE) null else wrongRom("checksum $hex")
    }

    private fun wrongRom(detail: String) =
        "This is not the supported ROM.\n\nThe port needs the World / US release of Super Mario Bros. (.nes). Choose another engine for this game to play other versions.\n\nThis file: $detail"
}
