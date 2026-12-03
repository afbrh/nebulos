package com.noryan.nebulos.api

import android.content.Context
import android.util.Log
import java.io.File

/**
 * A game library the APK does not carry. Cores whose native library holds code made from the player's own game (translated, recompiled) must not ship
 * it: the Mac builder makes the library from the player's ROM and copies it to `<external files>/staged/<core>/lib<name>.so`, with `build.txt` beside
 * it (line 1: the engine id, line 2: the library's size in bytes, written last). The app takes it into its private folder (`files/<core>/game`, the
 * only place the system lets it load code from) and loads it from there.
 *
 * The engine id ties a library to the engine inside this APK: a core raises its id whenever its engine's calls into the game library change, and the
 * builder reads the same id from the core's `ENGINE_ID` file (see mac-builder/prep_extra.py). A library built for another id is refused with a message.
 */
object StagedGameLibrary {
    private const val TAG = "StagedGameLibrary"

    private fun staged(ctx: Context, core: String) = File(ctx.getExternalFilesDir(null) ?: ctx.filesDir, "staged/$core")
    private fun privateDir(ctx: Context, core: String) = File(ctx.filesDir, "$core/game")

    /** Where the loaded library lives (inside the app's private folder). */
    fun file(ctx: Context, core: String, name: String) = File(privateDir(ctx, core), "lib$name.so")

    /** A file the Mac staged beside the library (data made from the player's game), as the app now has it; may not exist. */
    fun extra(ctx: Context, core: String, name: String) = File(privateDir(ctx, core), name)

    /**
     * Makes the library ready (takes in a new one the Mac put down) and loads it with `System.load`. Returns null when it is loaded, else the
     * message to show the player. Call before anything that needs the library's native methods (for SDL cores: before `super.onCreate`).
     */
    @JvmStatic
    fun load(ctx: Context, core: String, name: String, engineId: String, gameName: String): String? {
        check(ctx, core, name, engineId, gameName)?.let { return it }
        return try {
            java.lang.System.load(file(ctx, core, name).absolutePath)
            null
        } catch (t: Throwable) {
            Log.e(TAG, "load failed", t)
            "$gameName's code could not be loaded (${t.message}).\n\nBuild it again with the Nebulos Builder."
        }
    }

    /** Like [load] without loading: takes in a staged library and returns null when one of the right engine id is in place, else the message to show. */
    @JvmStatic
    fun check(ctx: Context, core: String, name: String, engineId: String, gameName: String): String? {
        refresh(ctx, core, name, engineId)
        val stamp = File(privateDir(ctx, core), "build.txt")
        val stampOk = stamp.isFile && stamp.readLines().firstOrNull()?.trim() == engineId
        if (file(ctx, core, name).isFile && stampOk) return null
        return "$gameName's code is not on this device yet.\n\nIt is built from your own copy of the game, so it is not part of the app. " +
            "Run the Nebulos Builder on your Mac with this game ticked: it builds the code and copies it here."
    }

    /** Moves a complete staged library (right engine id, size matching) and the files staged beside it into the private folder. Safe to call any time. */
    @JvmStatic
    fun refresh(ctx: Context, core: String, name: String, engineId: String) {
        runCatching {
            val dir = staged(ctx, core)
            val from = File(dir, "lib$name.so")
            val note = File(dir, "build.txt").takeIf { it.isFile }?.readLines().orEmpty()
            if (!from.isFile || note.size < 2) return
            if (note[1].trim().toLongOrNull() != from.length()) return      // still being copied
            if (note[0].trim() != engineId) {
                Log.w(TAG, "$core: staged library is for engine ${note[0].trim()}, this app has $engineId")
                return
            }
            val into = privateDir(ctx, core)
            into.deleteRecursively()
            into.mkdirs()
            val part = File(into, "lib$name.so.part")
            from.inputStream().use { i -> part.outputStream().use { o -> i.copyTo(o) } }
            dir.listFiles()?.filter { it.isFile && it.name != "build.txt" && it.name != from.name }?.forEach { f ->
                f.inputStream().use { i -> File(into, f.name).outputStream().use { o -> i.copyTo(o) } }
            }
            val lib = file(ctx, core, name)
            if (!part.renameTo(lib)) return
            lib.setReadOnly()
            File(into, "build.txt").writeText("$engineId\n${lib.length()}\n")
            dir.deleteRecursively()
            Log.i(TAG, "$core: took in the library the Mac built (${lib.length()} bytes)")
        }.onFailure { Log.e(TAG, "take-in failed", it) }
    }
}
