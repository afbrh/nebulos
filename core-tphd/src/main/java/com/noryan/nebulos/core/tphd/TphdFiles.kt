package com.noryan.nebulos.core.tphd

import android.content.Context
import android.os.StatFs
import android.util.Log
import java.io.File

/**
 * The unpacked game (code, content, meta; about 4.6 GB), made once from the user's `.wua` by the project's own extractor (`libtphd_extract.so`, run as
 * a program), in `Nebulos-gamedata/<title>/game` on the volume that holds the ROM.
 */
internal object TphdFiles {
    private const val TAG = "TphdFiles"
    private const val GB = 1024L * 1024 * 1024

    class Failure(message: String) : Exception(message)

    fun gameDir(ctx: Context, rom: String): File {
        val volume = Regex("^(/storage/[^/]+)/").find(rom)?.groupValues?.get(1)?.let { File(it) }
        val base = if (volume != null && volume.isDirectory && volume.canWrite()) File(volume, "Nebulos-gamedata")
                   else File(ctx.getExternalFilesDir(null) ?: ctx.filesDir, "tphd-gamedata")
        return File(base, "${TphdCore.TITLE_ID}/game")
    }

    /** Blocks (call off the main thread). Returns the game folder, unpacking first when it is not complete. */
    fun ensure(ctx: Context, rom: String, preparedDir: String?, progress: (Float, String) -> Unit): File {
        // preparedDir: the game folder a computer unpacked and copied (then there is no `.wua` on the device)
        val dir = preparedDir?.let(::File) ?: gameDir(ctx, rom)
        val done = File(dir.parentFile, "game.complete")
        if (done.isFile && File(dir, "code/Zelda.rpx").isFile) return dir
        if (preparedDir != null) throw Failure("The game's files are not complete:\n${dir.path}\nCopy them again from the computer.")
        val source = File(rom)
        if (!source.isFile) throw Failure("The game file was not found:\n$rom")
        val tool = File(ctx.applicationInfo.nativeLibraryDir, "libtphd_extract.so")
        if (!tool.isFile) throw Failure("The game-file extractor is missing from this build.")
        val parent = dir.parentFile!!.also { it.mkdirs() }
        val part = File(parent, "game.part")
        part.deleteRecursively(); dir.deleteRecursively(); done.delete()
        val free = runCatching { StatFs(parent.path).availableBytes }.getOrDefault(Long.MAX_VALUE)
        if (free < 6 * GB) throw Failure("Not enough free space for the first launch.\nThe game needs about 5 GB on the card that holds the ROM; ${free / GB} GB are free.")
        val p = ProcessBuilder(tool.path, "--title", TphdCore.TITLE_ID, "--progress", "extract", source.path, part.path).redirectErrorStream(true).start()
        var phase = "Checking the game file"
        val tail = ArrayDeque<String>()
        p.inputStream.bufferedReader().useLines { lines ->
            for (line in lines) {
                val words = line.split(' ')
                when {
                    words[0] == "phase" -> phase = if (words.getOrNull(1) == "extract") "Unpacking the game" else "Checking the game file"
                    words[0] == "progress" && words.size == 3 -> {
                        val total = words[2].toDoubleOrNull() ?: 0.0
                        val at = if (total > 0) ((words[1].toDoubleOrNull() ?: 0.0) / total).toFloat() else 0f
                        progress(at, "$phase (first launch only): ${(at * 100).toInt()}%")
                    }
                    else -> { Log.i(TAG, line); tail.addLast(line); if (tail.size > 6) tail.removeFirst() }
                }
            }
        }
        val code = p.waitFor()
        if (code != 0) { part.deleteRecursively(); throw Failure("Unpacking the game failed (code $code).\n${tail.lastOrNull().orEmpty()}") }
        if (!File(part, "code/Zelda.rpx").isFile) { part.deleteRecursively(); throw Failure("The game file holds no Twilight Princess HD program.") }
        if (!part.renameTo(dir)) throw Failure("The unpacked game could not be put in place (${part.path}).")
        done.writeText(TphdCore.TITLE_ID)
        return dir
    }
}
