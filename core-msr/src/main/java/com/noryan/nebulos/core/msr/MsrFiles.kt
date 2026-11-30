package com.noryan.nebulos.core.msr

import android.content.Context
import com.noryan.nebulos.api.save.SaveRoot
import java.io.File
import java.util.function.BiConsumer

/**
 * Where the port finds things. Its own folder is `Android/data/<Nebulos>/files/msr` (settings, logs and, put there from the Mac by
 * msr-src/nebulos/push.sh, the library recompiled from the user's game); the game is the user's ROM where it is; saves and quick saves are in
 * Nebulos' save folder (`_Nebulos/msr-core`).
 */
object MsrFiles {
    /** The game's code, relative to the port's folder (the port reads exactly this path). */
    const val MODULE = "user/msr/recomp-android/libmsr_aot.so"

    fun folder(ctx: Context): File = File(ctx.getExternalFilesDir(null), "msr")

    /** Null when the game can start (the port's folder and environment are then set), otherwise why not. */
    @JvmStatic
    fun prepare(ctx: Context, romPath: String?, env: BiConsumer<String, String>): String? {
        val rom = romPath?.let(::File)
        if (rom == null || !rom.isFile || !rom.canRead()) return "The ROM could not be read."
        val root = folder(ctx)
        val user = File(root, "user/msr")
        if (!user.isDirectory && !user.mkdirs()) return "The game's folder could not be made."
        if (!File(root, MODULE).isFile) {
            return "The game's code is not on this device yet.\n\nIt is built from your own game on the Mac and copied here " +
                "(msr-src/nebulos/push.sh)."
        }
        File(user, "game-path.txt").writeText(rom.absolutePath + "\n")
        env.accept("PWR_SAVE_DIR", SaveRoot.coreSubDir(ctx, "msr", "saves").absolutePath)
        env.accept("MSR_STATE_DIR", SaveRoot.coreSubDir(ctx, "msr", "states").absolutePath)
        return null
    }
}
