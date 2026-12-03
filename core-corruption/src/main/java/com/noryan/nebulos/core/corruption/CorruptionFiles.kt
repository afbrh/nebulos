package com.noryan.nebulos.core.corruption

import android.content.Context
import com.noryan.nebulos.api.save.SaveRoot
import java.io.File

/**
 * The core's own folder (`Android/data/<Nebulos>/files/corruption`, so the logs can be read from a computer), which stands in for the PC port's program folder: the data files that ship next to the executable, and
 * `UserData/` (settings, logs, shader cache). The Wii save memory lives in `_Nebulos/corruption-core/save`.
 */
internal object CorruptionFiles {
    /** Bump when the packaged data files change: they are copied out again. */
    private const val DATA_VERSION = "3"

    fun prepare(ctx: Context): File {
        val base = File(ctx.getExternalFilesDir(null) ?: ctx.filesDir, "corruption").also { it.mkdirs() }
        val stamp = File(base, ".data-version")
        val wanted = "$DATA_VERSION ${ctx.packageManager.getPackageInfo(ctx.packageName, 0).lastUpdateTime}"
        if (runCatching { stamp.readText() }.getOrNull() != wanted) {
            copy(ctx, "corruption", base)
            stamp.writeText(wanted)
        }
        File(base, "portable.txt").let { if (!it.exists()) it.writeText("") }   // everything user-side goes to UserData/ beside the "program"
        File(base, "UserData").mkdirs()
        return base
    }

    /** The Wii's save memory. No symlink: the game checks for them, and it is told the folder instead (MP3_NAND_ROOT). */
    fun saveRoot(ctx: Context): File = SaveRoot.coreSubDir(ctx, "corruption", "save")

    /** A new game asks for a Mii: adds the default one when the save memory holds no Mii database. An existing database is never touched. */
    fun seedMii(ctx: Context, save: File) {
        val db = File(save, "shared2/menu/FaceLib/RFL_DB.dat")
        if (db.exists()) return
        db.parentFile?.mkdirs()
        val part = File(db.path + ".part")
        // made from the player's own program file: the Mac builder stages it with the game library (it is not in the APK)
        val source = com.noryan.nebulos.api.StagedGameLibrary.extra(ctx, CorruptionCore.id, "RFL_DB.dat")
        if (!source.isFile) throw java.io.IOException("The default Mii is not on this device yet: build the game with the Nebulos Builder")
        source.inputStream().use { i -> part.outputStream().use { o -> i.copyTo(o) } }
        if (!part.renameTo(db)) throw java.io.IOException("Could not add the default Mii")
    }

    private fun copy(ctx: Context, asset: String, to: File) {
        val children = ctx.assets.list(asset).orEmpty()
        if (children.isEmpty()) {
            to.parentFile?.mkdirs()
            ctx.assets.open(asset).use { i -> to.outputStream().use { o -> i.copyTo(o) } }
        } else {
            to.mkdirs()
            for (c in children) copy(ctx, "$asset/$c", File(to, c))
        }
    }
}
