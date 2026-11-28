package com.noryan.nebulos.core.otherm

import android.content.Context
import android.os.ParcelFileDescriptor
import android.os.SystemClock
import android.util.Log
import com.noryan.nebulos.recomp.RecompGameFiles
import org.json.JSONObject
import java.io.File
import java.security.MessageDigest
import java.util.concurrent.atomic.AtomicBoolean
import kotlin.concurrent.thread

/**
 * The files the port runs from:
 *  - the engine's own (assets `otherm_runtime`), unpacked into `<files>/otherm/runtime` whenever the build changed;
 *  - the game's (`sys/`, `files/`, about 7 GB), unpacked from the user's own disc image on the first launch into `<image's volume>/Nebulos-gamedata/R3OE01/DATA`
 *    (the internal volume usually has no room); `main.dol` is checked against the one build the port was translated from.
 */
object OthermFiles {
    private const val TAG = "OthermFiles"
    private const val MAIN_DOL_SHA256 = "8aa8be89f491ddc70ba52efb42171140184c0ad25fe056b0e08e8eaa67841a22"
    private const val NEEDED_BYTES = 7_600_000_000L

    private fun fail(msg: String): Nothing = throw RecompGameFiles.Failure(OthermCore.GAME_TITLE, msg)

    /** Unpacks the engine's files when this build's differ from the ones there. */
    fun runtimeDir(ctx: Context): File {
        val dir = File(ctx.filesDir, "otherm/runtime")
        val want = ctx.assets.open("otherm_runtime/build.txt").bufferedReader().use { it.readText().trim() }
        val stamp = File(dir, "build.txt")
        if (stamp.isFile && stamp.readText().trim() == want) return dir
        dir.deleteRecursively()
        copyAssets(ctx, "otherm_runtime", dir)
        stamp.writeText(want)   // last of all: an unpack cut short is redone at the next start
        return dir
    }

    private fun copyAssets(ctx: Context, path: String, out: File) {
        if (path == "otherm_runtime/build.txt") return
        val children = ctx.assets.list(path).orEmpty()
        if (children.isNotEmpty()) {
            out.mkdirs()
            for (c in children) copyAssets(ctx, "$path/$c", File(out, c))
        } else {
            out.parentFile?.mkdirs()
            ctx.assets.open(path).use { i -> out.outputStream().use { o -> i.copyTo(o) } }
        }
    }

    /** Where the game's files go: the disc image's own volume (the SD card), else the data folder. */
    fun gameDir(image: String, dataRoot: File): File {
        val volume = Regex("^/storage/[0-9A-Fa-f-]+(?=/)").find(image)?.value?.let { File(it) }
        return if (volume != null && volume.isDirectory && volume.canWrite()) File(volume, "Nebulos-gamedata/${OthermCore.GAME_ID}/DATA")
        else File(dataRoot, "Disc/DATA")
    }

    private fun complete(dir: File): Boolean = runCatching {
        val m = JSONObject(File(dir.parentFile, "otherm-dump.json").readText())
        File(dir, "sys/main.dol").isFile && File(dir, "sys/boot.bin").isFile && File(dir, "files").isDirectory && m.getInt("files") > 0 &&
            File(dir, "files/rel/Release/game.rel").isFile
    }.getOrDefault(false)

    /** Blocks (call off the main thread). Returns the game folder (sys/, files/). */
    fun prepare(image: String, dataRoot: File, progress: (Float, String) -> Unit): File {
        val dir = gameDir(image, dataRoot)
        if (complete(dir)) return dir
        val disc = File(image)
        if (!disc.isFile) fail("The disc image is missing:\n$image")
        val parent = dir.parentFile ?: fail("No folder for the game files.")
        parent.mkdirs()
        if (parent.usableSpace + sizeOf(dir) < NEEDED_BYTES) {
            fail("Not enough free space: the first launch needs about 8 GB free on\n${parent.path}")
        }
        val part = File(parent, "DATA.part")
        part.deleteRecursively()
        File(parent, "otherm-dump.json").delete()
        val text = "Unpacking the game from your disc image (first launch only, several minutes)"
        progress(0f, text)
        val running = AtomicBoolean(true)
        val started = SystemClock.elapsedRealtime()
        val watcher = thread(name = "otherm-progress") {
            while (running.get()) {
                val f = OthermNative.nativeExtractProgress()
                if (f >= 0f) progress(f.coerceAtMost(0.99f), text)
                try { Thread.sleep(500) } catch (_: InterruptedException) { }
            }
        }
        val error = try {
            val fd = ParcelFileDescriptor.open(disc, ParcelFileDescriptor.MODE_READ_ONLY).detachFd()
            OthermNative.nativeExtract(fd, part.absolutePath)
        } finally {
            running.set(false); watcher.interrupt(); watcher.join()
        }
        if (error != null) { part.deleteRecursively(); fail("The disc image could not be unpacked:\n$error") }
        val dol = File(part, "sys/main.dol")
        if (!dol.isFile || sha256(dol) != MAIN_DOL_SHA256) {
            part.deleteRecursively()
            fail("This disc is not the version the port was made from.\nIt needs Metroid: Other M, USA (R3OE01), revision 1.")
        }
        dir.deleteRecursively()
        if (!part.renameTo(dir)) fail("The unpacked game could not be moved into place:\n${dir.path}")
        val count = dir.walkTopDown().count { it.isFile }
        File(parent, "otherm-dump.json").writeText(JSONObject().put("files", count).toString())
        Log.i(TAG, "unpacked $count files in ${(SystemClock.elapsedRealtime() - started) / 1000}s")
        return dir
    }

    private fun sizeOf(dir: File): Long = if (dir.isDirectory) dir.walkTopDown().filter { it.isFile }.sumOf { it.length() } else 0L

    private fun sha256(f: File): String {
        val md = MessageDigest.getInstance("SHA-256")
        f.inputStream().use { s -> val b = ByteArray(1 shl 16); while (true) { val n = s.read(b); if (n < 0) break; md.update(b, 0, n) } }
        return md.digest().joinToString("") { "%02x".format(it) }
    }

    /**
     * The port's settings file: the keys Nebulos owns are (re)written on every launch (where the game files are, no start screen of the port's, no updater);
     * everything else, including what the player changes in the port's Options, is left alone. [first] values are only written into a new file.
     */
    fun writeConfig(dataRoot: File, game: File) {
        val file = File(dataRoot, "Config.toml")
        val lines = if (file.isFile) file.readLines().toMutableList() else mutableListOf()
        if (lines.isEmpty()) {
            set(lines, "video", "aspect_mode", "2")   // Fill: on a 4:3 screen, the 4:3 view
        }
        // Every launch: the generic "ubershader" crashes the Nova's graphics driver, so a draw is skipped for the moment its shader compiles.
        set(lines, "video", "shader_compilation", "\"skip\"")
        set(lines, "paths", "dvd_root", quote(game.absolutePath))
        set(lines, "game", "show_launcher", "false")
        set(lines, "game", "check_updates", "false")
        dataRoot.mkdirs()
        file.writeText(lines.joinToString("\n", postfix = "\n"))
    }

    private fun quote(s: String) = "\"" + s.replace("\\", "\\\\").replace("\"", "\\\"") + "\""

    /** Sets `key = value` in `[section]`, adding either if missing. */
    internal fun set(lines: MutableList<String>, section: String, key: String, value: String) {
        val header = lines.indexOfFirst { it.trim() == "[$section]" }
        if (header < 0) {
            lines.add("[$section]")
            lines.add("$key = $value")
            return
        }
        var i = header + 1
        while (i < lines.size && !lines[i].trim().startsWith("[")) {
            if (Regex("^\\s*${Regex.escape(key)}\\s*=.*").matches(lines[i])) { lines[i] = "$key = $value"; return }
            i++
        }
        lines.add(header + 1, "$key = $value")
    }
}
