package com.noryan.nebulos.core.mpr

import android.content.Context
import android.os.StatFs
import android.util.Log
import com.noryan.nebulos.recomp.RecompGameFiles
import org.json.JSONObject
import java.io.File

/**
 * First launch: takes Metroid Prime Remastered 1.0.0's `exefs/` and `romfs/` out of the user's own XCI with hactool (libhactool.so from :core-smo, run from the
 * native library folder) and the user's own `prod.keys`. The core runs the base game (no update): the largest program NCA.
 *
 * Where things go (nothing is shared with any other game):
 *  - `<external files>/native-dumps/010012101468C000/exefs` and the marker: the data folder RecompGameFiles keeps for every game.
 *  - the RomFS (about 7 GB) goes to `<cartridge's volume>/Nebulos-gamedata/010012101468C000/romfs` (the volume the XCI is on, e.g. the SD card), and
 *    `romfs.override` in the data folder points to it. It is built as `romfs.part` and renamed when complete.
 *  - the NCAs are staged next to it (`.xci-tmp`) and removed afterwards: the volume needs about 16 GB free for the first launch (about 8 GB afterwards).
 */
object MprXciDump : RecompGameFiles.Dumper {
    private const val TAG = "MprXciDump"
    private const val GB = 1024L * 1024 * 1024
    private const val ROMFS_BYTES = 7_000_000_000f

    /** Where this game's RomFS lives for a cartridge at [gamePath]: its own folder on the cartridge's volume, else next to the ExeFS. */
    fun romfsHome(gamePath: String, dataDir: File): File {
        val vol = Regex("^(/storage/[^/]+)/").find(gamePath)?.groupValues?.get(1)?.let { File(it) }
        return if (vol != null && vol.isDirectory && vol.canWrite()) File(vol, "Nebulos-gamedata/${MprCore.TITLE_ID}/romfs") else File(dataDir, "romfs")
    }

    override fun dump(ctx: Context, gamePath: String, dir: File, gameName: String, progress: (Float, String) -> Unit): JSONObject {
        val ext = gamePath.substringAfterLast('.', "").lowercase()
        if (ext != "xci") throw RecompGameFiles.Failure(gameName, "$gameName must be an XCI (cartridge image) for this core.\nA .$ext file is not supported yet.")
        val hactool = File(ctx.applicationInfo.nativeLibraryDir, "libhactool.so")
        if (!hactool.isFile) throw RecompGameFiles.Failure(gameName, "The game-file extractor is missing from this build.")
        val keys = File(ctx.getExternalFilesDir(null), "keys/prod.keys")
        if (!keys.isFile) throw RecompGameFiles.Failure(gameName, "Your Switch keys were not found.\nPut your own prod.keys in the Nebulos keys folder:\n${keys.parent}")

        val romfs = romfsHome(gamePath, dir)
        val part = File(romfs.parentFile, "romfs.part")
        val doneMark = File(romfs.parentFile, "romfs.complete")
        val romfsDone = doneMark.isFile && romfs.isDirectory
        val tmp = File(romfs.parentFile, ".xci-tmp")
        romfs.parentFile?.mkdirs()
        if (!romfsDone) {
            val free = runCatching { StatFs(romfs.parentFile!!.path).availableBytes }.getOrDefault(Long.MAX_VALUE)
            if (free < 16 * GB) throw RecompGameFiles.Failure(gameName, "Not enough free space for the first launch.\n$gameName needs about 16 GB free on the volume holding the game file (about 8 GB are kept afterwards); ${free / GB} GB are free.")
        }
        tmp.deleteRecursively(); tmp.mkdirs()
        try {
            progress(0.01f, "Reading $gameName from the XCI (first launch only)")
            var nca = 0
            run(hactool, listOf("-k", keys.path, "--disablekeywarns", "-t", "xci", "--securedir=${tmp.path}", gamePath)) { line ->
                if (line.startsWith("Saving ") && line.contains(".nca")) { nca++; progress(0.01f + 0.30f * (nca / 12f).coerceAtMost(1f), "Reading $gameName from the XCI (first launch only)") }
            }
            val programs = tmp.listFiles { f -> f.isFile && f.name.endsWith(".nca") && !f.name.endsWith(".cnmt.nca") && f.length() > 20L * 1024 * 1024 }
                ?.sortedByDescending { it.length() }.orEmpty()
            if (programs.isEmpty()) throw RecompGameFiles.Failure(gameName, "No game data was found in the XCI.\n(Is it a complete, unmodified dump of the cartridge?)")
            val base = programs[0]

            // the ExeFS and, unless it is already there, the RomFS
            dir.listFiles()?.forEach { if (it.name != "romfs") it.deleteRecursively() }
            File(dir, "romfs").mkdirs()
            val args = mutableListOf("-k", keys.path, "--disablekeywarns", "-t", "nca", "--exefsdir=${File(dir, "exefs").path}")
            if (!romfsDone) { part.deleteRecursively(); args += "--romfsdir=${part.path}" }
            args += base.path
            var files = 0
            progress(0.31f, "Extracting $gameName game files (first launch only)")
            run(hactool, args) { line ->
                if (line.startsWith("Saving ")) { files++; progress(0.31f + 0.67f * (part.walkTopDown().filter { it.isFile }.sumOf { it.length() } / ROMFS_BYTES).coerceAtMost(1f), "Extracting $gameName game files (first launch only): $files") }
            }
            if (!romfsDone) {
                romfs.deleteRecursively()
                if (!part.renameTo(romfs)) throw RecompGameFiles.Failure(gameName, "Could not finish the game files (${part.path}).")
                doneMark.writeText("1.0.0")
            }

            val main = File(dir, "exefs/main")
            if (!main.isFile || !File(dir, "exefs/sdk").isFile) throw RecompGameFiles.Failure(gameName, "The game file's program could not be read.")
            // the runtime reads the RomFS where it is; `romfs.override` (RecompGameFiles) tells it
            if (romfs.absolutePath != File(dir, "romfs").absolutePath) File(dir, "romfs.override").writeText(romfs.absolutePath)
            progress(1f, "$gameName game files ready")
            return JSONObject().put("ok", true).put("displayVersion", "1.0.0").put("version", "1.0.0").put("source", "XCI base (hactool)")
        } finally {
            tmp.deleteRecursively()
            part.takeIf { it.exists() && !doneMark.isFile }?.deleteRecursively()
        }
    }

    private fun run(exe: File, args: List<String>, onLine: (String) -> Unit) {
        val p = ProcessBuilder(listOf(exe.path) + args).redirectErrorStream(true).start()
        val tail = ArrayDeque<String>()
        p.inputStream.bufferedReader().useLines { lines -> lines.forEach { l -> onLine(l); tail.addLast(l); if (tail.size > 6) tail.removeFirst() } }
        val code = p.waitFor()
        if (code != 0) {
            Log.e(TAG, "hactool exit $code: ${tail.joinToString(" | ")}")
            throw RecompGameFiles.Failure(MprCore.GAME_TITLE, "Reading the game file failed (hactool exit $code).\n${tail.lastOrNull().orEmpty()}")
        }
    }
}
