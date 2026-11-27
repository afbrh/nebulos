package com.noryan.nebulos.core.smg2

import android.content.Context
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.recomp.RecompSaveData
import java.io.File

/** Folders of the Super Mario Galaxy 2 core: everything is its own, nothing is shared with any other game. */
object Smg2Files {
    class Folders(val root: File, val support: File, val cache: File)

    /** The extracted disc (`files/` + `sys/`): on the internal volume (an SD card writes the ~3,900 small files slowly), a cache of the user's own game, rebuilt from the disc image if lost. */
    fun gameDir(ctx: Context): File =
        File(File(ctx.getExternalFilesDir(null)?.takeIf { it.isDirectory || it.mkdirs() } ?: ctx.filesDir, "native-dumps"), "SB4E01")

    private fun marker(game: File) = File(game, "nebulos-dump.json")
    fun isExtracted(game: File): Boolean = marker(game).isFile && File(game, "sys/main.dol").isFile && File(game, "files").isDirectory
    fun markExtracted(game: File) { runCatching { marker(game).writeText("{\"ok\":true,\"gameId\":\"SB4E01\",\"source\":\"disc image (nod)\"}") } }

    private const val OURS = "# Nebulos controls"

    /**
     * What Nebulos fixes in the port's user folder before each start:
     *  - `settings.txt` (the console settings): `aspect_ratio=0`, the game's own 4:3 mode, which fills the screen; other lines are kept.
     *  - `controls.txt`: the north pad button (Nebulos B, see [Smg2Session]) is `PlayJump`: jump while Mario is in play, back (Wii B) in menus. It is the title screen's
     *    A+B shortcut ([Start] by default) that loses its button, so A and B are pressed together there. A file the game's own menu has rewritten (no header) is left alone.
     */
    fun applySettings(support: File) {
        support.mkdirs()
        val settings = File(support, "settings.txt")
        val kept = if (settings.isFile) settings.readLines().filterNot { it.startsWith("aspect_ratio=") } else emptyList()
        settings.writeText((kept + "aspect_ratio=0").joinToString("\n", postfix = "\n"))
        val controls = File(support, "controls.txt")
        if (!controls.isFile || controls.useLines { it.firstOrNull() }?.startsWith(OURS) == true)
            controls.writeText("$OURS\nStart=Key:Return,Key:KeypadEnter\nPlayJump=Pad:North\n")
    }

    /** `files/smg2` (internal):`cache` (Dawn + pipeline caches) and `support` (a link to `_Nebulos/smg2-core`: saves, settings, controls, logs). */
    fun prepareFolders(ctx: Context): Folders {
        val root = File(ctx.filesDir, "smg2").also { it.mkdirs() }
        val cache = File(root, "cache").also { it.mkdirs() }
        // the port's user folder (the NAND with the save file, display and control settings, logs) lives in the _Nebulos folder
        RecompSaveData.link(ctx, "smg2", root, sub = "support", linkName = "support")
        val support = File(root, "support").also { it.mkdirs() }
        return Folders(root, support, cache)
    }
}
