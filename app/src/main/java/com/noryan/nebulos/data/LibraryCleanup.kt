package com.noryan.nebulos.data

import android.content.Context
import android.util.Log
import com.noryan.nebulos.CoreBootstrap
import java.io.File

/**
 * When a game is taken off the device (mac-builder), everything of it goes except its saves. The computer can only reach the folders it made, so
 * the app removes what it keeps in its own folders: for every core that no game in the computer's list uses any more, its private data
 * (extracted game libraries, caches, converted data, shader caches, logs). Saves live in the saves folder (`_nebulos/<core>-core`), never here.
 * Runs only against a list that was read correctly (an unreadable list removes nothing).
 */
object LibraryCleanup {
    private const val TAG = "LibraryCleanup"
    /** Private folders that are not one core's data. */
    private val KEEP = setOf("drivers", "boxart", "staged", "share", "no_backup", "cache", "native-dumps", "databases", "shared_prefs")

    fun run(ctx: Context, usedCores: Set<String>) {
        val absent = CoreBootstrap.CORE_IDS.filter { it !in usedCores }
        if (absent.isEmpty()) return
        val roots = listOfNotNull(ctx.filesDir, ctx.getExternalFilesDir(null), ctx.noBackupFilesDir, ctx.cacheDir, ctx.codeCacheDir, File(ctx.filesDir, "staged"), ctx.externalCacheDir)
        var freed = 0L
        for (root in roots) for (f in root.listFiles().orEmpty()) {
            val n = f.name
            if (n in KEEP || absent.none { n == it || n.startsWith("$it-") || n.startsWith("${it}_") }) continue
            freed += size(f)
            f.deleteRecursively()
        }
        // data kept outside a folder named for the core
        if ("sly" in absent) File(ctx.filesDir, "share/SafeHouse").takeIf { it.exists() }?.let { freed += size(it); it.deleteRecursively() }
        if (freed > 0) Log.i(TAG, "removed ${freed shr 20} MB of data of cores with no game")
    }

    private fun size(f: File): Long = if (f.isFile) f.length() else f.listFiles()?.sumOf { size(it) } ?: 0L
}
