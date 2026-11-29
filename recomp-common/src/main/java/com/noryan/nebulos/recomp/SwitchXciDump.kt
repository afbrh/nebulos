package com.noryan.nebulos.recomp

import android.content.Context
import android.util.Log
import org.json.JSONObject
import java.io.File

/**
 * First launch of a Switch port: takes `exefs/` and `romfs/` out of the user's own XCI with hactool (libhactool.so from :core-smo, run from the native library folder)
 * and the user's own `prod.keys`. Used by Breath of the Wild and Tears of the Kingdom, whose cartridges carry the base program, usually an update and (BotW) DLC.
 *
 * The NCAs are told apart by their headers, not by size alone: only this title's `Program` NCAs count (the largest is the base game, the next one the update, applied over
 * it with `--basenca`; DLC is `PublicData` and ignored). The version shown to the runtime is read from the matching `Control` NCA's `control.nacp`.
 *
 * Only a version inside the XCI is applied: an update kept as a separate NSP is not read. The NCAs are staged beside the output and removed afterwards, so the first
 * launch needs free space for roughly the XCI twice over.
 *
 * hactool prints key material in its NCA information, so its output is never logged for those calls.
 */
class SwitchXciDump(private val titleId: String, private val romfsFiles: Int) : RecompGameFiles.Dumper {

    override fun dump(ctx: Context, gamePath: String, dir: File, gameName: String, progress: (Float, String) -> Unit): JSONObject {
        fun fail(message: String): Nothing = throw RecompGameFiles.Failure(gameName, message)
        val ext = gamePath.substringAfterLast('.', "").lowercase()
        if (ext != "xci") fail("$gameName must be an XCI (cartridge image) for this core.\nA .$ext file is not supported yet.")
        val hactool = File(ctx.applicationInfo.nativeLibraryDir, "libhactool.so")
        if (!hactool.isFile) fail("The game-file extractor is missing from this build.")
        val keys = File(ctx.getExternalFilesDir(null), "keys/prod.keys")
        if (!keys.isFile) fail("Your Switch keys were not found.\nPut your own prod.keys in the Nebulos keys folder:\n${keys.parent}")
        val base = listOf("-k", keys.path, "--disablekeywarns")
        val reading = "Reading $gameName from the XCI (first launch only)"

        val tmp = File(dir.parentFile, ".$titleId-xci-tmp").also { it.deleteRecursively(); it.mkdirs() }
        try {
            dir.deleteRecursively(); dir.mkdirs()
            val needed = File(gamePath).length() * 2 + SPARE_BYTES
            if (dir.usableSpace < needed) fail("Not enough free space to prepare $gameName.\nIt needs about ${needed / 1_000_000_000} GB free on the first launch.")

            progress(0.02f, reading)
            var nca = 0
            run(hactool, base + listOf("-t", "xci", "--securedir=${tmp.path}", gamePath), gameName) { line ->
                if (line.startsWith("Saving ") && line.contains(".nca")) { nca++; progress(0.02f + 0.20f * (nca / 12f).coerceAtMost(1f), reading) }
            }

            val infos = tmp.listFiles { f -> f.isFile && f.name.endsWith(".nca") && !f.name.endsWith(".cnmt.nca") }.orEmpty().map { f ->
                val lines = ArrayList<String>()
                run(hactool, base + listOf("-t", "nca", f.path), gameName, logTail = false) { l -> if (l.startsWith("Title ID:") || l.startsWith("Content Type:")) lines.add(l) }
                parseNcaInfo(f, lines)
            }.filter { it.titleId.equals(titleId, ignoreCase = true) }

            val programs = infos.filter { it.contentType == "Program" }.sortedByDescending { it.file.length() }
            if (programs.isEmpty()) fail("No $gameName data was found in the XCI.\n(Is it a complete, unmodified dump of the cartridge?)")
            val game = programs[0].file
            val patch = programs.getOrNull(1)?.file

            // The update's control data names a higher version than the base game's.
            val versions = infos.filter { it.contentType == "Control" }.mapIndexedNotNull { i, c ->
                val out = File(tmp, "control$i")
                run(hactool, base + listOf("-t", "nca", "--romfsdir=${out.path}", c.file.path), gameName, logTail = false) {}
                File(out, "control.nacp").takeIf { it.isFile }?.let { nacpDisplayVersion(it.readBytes()) }
            }
            val version = (if (patch != null) versions.maxWithOrNull(::compareVersions) else versions.minWithOrNull(::compareVersions))
                ?: fail("The version of $gameName could not be read from the XCI.")

            val args = base + listOf("-t", "nca") + (if (patch != null) listOf("--basenca=${game.path}") else emptyList()) +
                listOf("--exefsdir=${File(dir, "exefs").path}", "--romfsdir=${File(dir, "romfs").path}", (patch ?: game).path)
            var files = 0
            val extracting = "Extracting $gameName game files (first launch only)"
            progress(0.22f, extracting)
            run(hactool, args, gameName, logTail = false) { line ->
                if (line.startsWith("Saving ")) {
                    files++
                    if (files % 50 == 0) progress(0.22f + 0.76f * (files.toFloat() / romfsFiles).coerceAtMost(1f), "$extracting: $files")
                }
            }
            if (!File(dir, "exefs/main").isFile || File(dir, "romfs").list().isNullOrEmpty()) { dir.deleteRecursively(); fail("The game files did not come out of the XCI.") }
            progress(1f, "$gameName game files ready")
            return JSONObject().put("ok", true).put("titleId", titleId).put("displayVersion", version).put("version", version)
                .put("source", if (patch != null) "XCI base + update (hactool)" else "XCI base program (hactool)")
        } catch (t: Throwable) {
            dir.deleteRecursively()
            throw t
        } finally {
            tmp.deleteRecursively()
        }
    }

    private fun run(exe: File, args: List<String>, gameName: String, logTail: Boolean = true, onLine: (String) -> Unit) {
        val p = ProcessBuilder(listOf(exe.path) + args).redirectErrorStream(true).start()
        val tail = ArrayDeque<String>()
        p.inputStream.bufferedReader().useLines { lines -> lines.forEach { l -> onLine(l); tail.addLast(l); if (tail.size > 6) tail.removeFirst() } }
        val code = p.waitFor()
        if (code != 0) {
            Log.e(TAG, "hactool exit $code" + if (logTail) ": ${tail.joinToString(" | ")}" else "")
            throw RecompGameFiles.Failure(gameName, "Reading the game file failed (hactool exit $code).")
        }
    }

    data class NcaInfo(val file: File, val titleId: String, val contentType: String)

    companion object {
        private const val TAG = "SwitchXciDump"
        private const val SPARE_BYTES = 1_000_000_000L
        /** Offset of the 16-byte display version string in `control.nacp`. */
        private const val NACP_VERSION = 0x3060

        /** The two lines this class reads from hactool's NCA information. */
        fun parseNcaInfo(file: File, lines: List<String>): NcaInfo {
            fun value(label: String) = lines.firstOrNull { it.startsWith(label) }?.substring(label.length)?.trim().orEmpty()
            return NcaInfo(file, value("Title ID:"), value("Content Type:"))
        }

        fun nacpDisplayVersion(nacp: ByteArray): String? {
            if (nacp.size < NACP_VERSION + 16) return null
            val raw = nacp.copyOfRange(NACP_VERSION, NACP_VERSION + 16)
            val end = raw.indexOf(0).let { if (it < 0) raw.size else it }
            return String(raw, 0, end, Charsets.UTF_8).trim().takeIf { it.isNotEmpty() }
        }

        /** "1.4.3" > "1.0.0", number by number. */
        fun compareVersions(a: String, b: String): Int {
            val x = a.split('.').map { it.toIntOrNull() ?: 0 }
            val y = b.split('.').map { it.toIntOrNull() ?: 0 }
            for (i in 0 until maxOf(x.size, y.size)) {
                val c = x.getOrElse(i) { 0 }.compareTo(y.getOrElse(i) { 0 })
                if (c != 0) return c
            }
            return 0
        }
    }
}
