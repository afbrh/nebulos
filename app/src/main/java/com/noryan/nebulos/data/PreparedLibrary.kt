package com.noryan.nebulos.data

import android.content.Context
import android.util.Log
import com.noryan.nebulos.BuildConfig
import org.json.JSONObject
import java.io.File

/**
 * A library prepared on a computer (mac-builder/nebulos_builder.py): `nebulos-library.json` in the app's own external folder lists
 * the installed games. While that file is there the app shows exactly those games, looks for no ROMs folder and needs no
 * All files access; without it the ROMs folder is scanned as always. A computer-only build (the trial) never scans: with no
 * list yet it shows no games.
 *
 *     {"version": 1, "saves": "<folder>", "games": [{"title", "file", "system", "size", "path", "prepared"?, "dataDir"?, "gameId"?, "core"?}]}
 *
 * `path` is what the core receives as the ROM path (use the game's old ROM path to keep its favourite, collections and saves).
 * With `prepared` true no file is there: the core runs from data the computer put in place (`dataDir` says where, for a core that
 * is told). `gameId` is the disc ID or PS2 serial some cores are chosen by; `core` names the core to run it (a per-game choice).
 */
object PreparedLibrary {
    private const val TAG = "PreparedLibrary"
    const val FILE = "nebulos-library.json"

    data class Entry(
        val title: String, val fileName: String, val system: String, val size: Long, val path: String,
        val prepared: Boolean, val dataDir: String?, val gameId: String?, val core: String?,
    )

    data class Library(val saves: String, val games: List<Entry>) {
        fun entry(path: String?): Entry? = games.firstOrNull { it.path == path }

        /** The library rows, keeping what the app already knows about a game (favourite, play count, collections via its id). */
        fun entities(previous: Map<String, GameEntity>): List<GameEntity> = games.map { e ->
            val p = previous[e.path]
            GameEntity(
                id = p?.id ?: 0, uri = e.path, realPath = e.path, fileName = e.fileName, title = e.title, system = e.system,
                sizeBytes = e.size, coreOverride = e.core ?: p?.coreOverride, favorite = p?.favorite ?: false,
                lastPlayedAt = p?.lastPlayedAt, playCount = p?.playCount ?: 0, gameId = e.gameId ?: p?.gameId,
            )
        }
    }

    private fun file(ctx: Context): File? = ctx.getExternalFilesDir(null)?.let { File(it, FILE) }

    /** Whether the library comes from the computer: a list is there, or this build takes no other ([BuildConfig.COMPUTER_LIBRARY_ONLY]). */
    fun active(ctx: Context): Boolean = BuildConfig.COMPUTER_LIBRARY_ONLY || file(ctx)?.isFile == true

    /** The ROM path a core is given for [g]: the listed path when its game has no file ([Entry.prepared]), else null (resolve it as a file). */
    fun preparedPath(ctx: Context, g: GameEntity): Entry? = load(ctx)?.entry(g.realPath)?.takeIf { it.prepared }

    /** The list, or null when there is none or it cannot be read (the reason is logged). */
    fun load(ctx: Context): Library? = file(ctx)?.takeIf { it.isFile }?.let { f ->
        runCatching { parse(f.readText()) }.onFailure { Log.e(TAG, "unreadable ${f.path}: $it") }.getOrNull()
    }

    private fun parse(text: String): Library {
        val root = JSONObject(text)
        require(root.getInt("version") == 1) { "unknown library version" }
        val list = root.getJSONArray("games")
        val games = (0 until list.length()).map { i ->
            val g = list.getJSONObject(i)
            Entry(
                title = g.getString("title"), fileName = g.getString("file"), system = g.getString("system"), size = g.getLong("size"),
                path = g.getString("path"), prepared = g.optBoolean("prepared"),
                dataDir = g.optString("dataDir").ifEmpty { null }, gameId = g.optString("gameId").ifEmpty { null },
                core = g.optString("core").ifEmpty { null },
            )
        }
        return Library(root.getString("saves"), games)
    }
}
