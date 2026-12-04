package com.noryan.nebulos.core.gb

import android.content.Context
import android.util.Log
import com.noryan.nebulos.api.StagedGameLibrary
import com.noryan.nebulos.recomp.RecompSaveData
import java.io.File

/** One game's staged library (made on the Mac by the Accreator) and its folders. [slug] is [GbCore.Game.slug]. */
object GbLibrary {
    private const val TAG = "GbLibrary"
    const val LIB = "gbgame"

    fun dataDir(ctx: Context, slug: String): File = File(ctx.filesDir, "gb-$slug").also { it.mkdirs() }

    /** The game's cartridge saves (`_Nebulos/gb-core/saves/<slug>`, linked as `saves` in the data folder), the folder gbrecomp's `--save-dir` wants. */
    fun saveDir(ctx: Context, slug: String): File {
        val data = dataDir(ctx, slug)
        return RecompSaveData.link(ctx, "gb", data, sub = "saves/$slug", linkName = "saves")
            ?: File(data, "saves").also { it.mkdirs(); Log.w(TAG, "saves link failed: saves stay in ${it.path}") }
    }

    fun file(ctx: Context, g: GbCore.Game): File = StagedGameLibrary.file(ctx, g.key, LIB)

    /** Null when the game's library is in place, else what to tell the player. */
    fun check(ctx: Context, g: GbCore.Game): String? = StagedGameLibrary.check(ctx, g.key, LIB, GbCore.ENGINE_ID, g.title)
}
