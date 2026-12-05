package com.noryan.nebulos.core.gow

import android.content.Context
import java.io.File

/**
 * The game's data: the runtime reads the disc's files from a folder (`<files>/gow/disc/SCUS_973.99`, PART1.PAK, the IOP modules, `.disc_layout`,
 * `.disc_meta`) in which every file sits at its original disc sector. The Mac builder (Accreator, tools/iso_extract.py) extracts them from the player's
 * disc and copies them here; a marker file records that the copy is complete. Nothing from the disc is ever in the APK.
 */
internal object GowData {
    private const val MARKER = ".nebulos_disc_version"
    const val DATA_VERSION = "1"
    const val BOOT_FILE = "SCUS_973.99"

    fun root(ctx: Context): File = File(ctx.getExternalFilesDir(null) ?: ctx.filesDir, "gow").apply { mkdirs() }
    fun discDir(ctx: Context): File = File(root(ctx), "disc")

    fun ready(ctx: Context): Boolean {
        val d = discDir(ctx)
        return File(d, MARKER).let { it.isFile && it.readText().trim() == DATA_VERSION } && File(d, BOOT_FILE).isFile && File(d, ".disc_layout").isFile
    }

    fun cancel() {}

    /** Null when the game can start, otherwise a user-facing error. */
    @Suppress("UNUSED_PARAMETER")
    fun ensureReady(ctx: Context, iso: String?, progress: (String) -> Unit): String? =
        if (ready(ctx)) null
        else "God of War's data is not on this device yet.\n\nTick the game in the Accreator and sync."
}
