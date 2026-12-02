package com.noryan.nebulos.core.nsmbu

import android.content.Context
import android.util.Log
import com.noryan.nebulos.recomp.RecompGameFiles
import org.json.JSONObject
import java.io.File
import java.util.concurrent.atomic.AtomicBoolean
import kotlin.concurrent.thread

/**
 * The files the port runs from, made on the first launch:
 *  - `native-dumps/0100EA80032EA000/exefs/` and `romfs.bin` (about 2.5 GB): the base game, taken out of the user's own XCI with hactool (ISC, (c) SciresM;
 *    libhactool.so from :core-smo) and their prod.keys; `main` is checked against the one build the port knows;
 *  - `<data root>/sysdata/0100000000000802.romfs`: the system's Mii data archive, out of the firmware imported into Nebulos;
 *  - `<data root>/mods43/`: the 4:3 view's layouts, made from the game's own ([NsmbuLayouts]).
 */
object NsmbuFiles {
    private const val TAG = "NsmbuFiles"
    private const val MII_ARCHIVE = "0100000000000802"
    private val MAIN_BUILD_ID = byteArrayOf(0xae.toByte(), 0xe6.toByte(), 0xdc.toByte(), 0xcc.toByte(), 0x06, 0xd9.toByte(), 0xc0.toByte(), 0x5b)
    private const val NEEDED_BYTES = 6_500_000_000L   // the cartridge's contents and the extracted game side by side

    private fun fail(msg: String): Nothing = throw RecompGameFiles.Failure(NsmbuCore.GAME_TITLE, msg)

    /** Blocks (call off the main thread). Returns the game folder (exefs/, romfs.bin). */
    fun prepare(ctx: Context, xci: String, dataRoot: File, progress: (Float, String) -> Unit): File {
        val dir = RecompGameFiles.dumpDir(ctx, NsmbuCore.TITLE_ID)
        if (!complete(dir)) extract(ctx, xci, dir, progress)
        val mii = File(dataRoot, "sysdata/$MII_ARCHIVE.romfs")
        if (!mii.isFile || mii.length() == 0L) systemArchive(ctx, mii, progress)
        NsmbuLayouts.ensure(File(dir, "romfs.bin"), File(dataRoot, "mods43")) { progress(Float.NaN, "Making the 4:3 menus (first launch only)") }
        return dir
    }

    private fun complete(dir: File): Boolean = runCatching {
        val m = JSONObject(File(dir, "nsmbu-dump.json").readText())
        File(dir, "exefs/main").isFile && File(dir, "romfs.bin").length() == m.getLong("romfsBytes")
    }.getOrDefault(false)

    private fun hactool(ctx: Context): File =
        File(ctx.applicationInfo.nativeLibraryDir, "libhactool.so").also { if (!it.isFile) fail("The game-file extractor is missing from this build.") }

    private fun keys(ctx: Context): File = File(ctx.getExternalFilesDir(null), "keys/prod.keys").also {
        if (!it.isFile) fail("Your Switch keys were not found.\nPut your own prod.keys in the Nebulos keys folder:\n${it.parent}")
    }

    private fun extract(ctx: Context, xci: String, dir: File, progress: (Float, String) -> Unit) {
        val game = File(xci)
        if (!game.isFile) fail("The game file is missing:\n$xci")
        if (game.extension.lowercase() != "xci") fail("${NsmbuCore.GAME_TITLE} must be an XCI (cartridge image) for this core.")
        val tool = hactool(ctx)
        val keys = keys(ctx)
        val tmp = File(dir.parentFile, ".nsmbu-xci-tmp").also { it.deleteRecursively(); it.mkdirs() }
        try {
            dir.deleteRecursively(); dir.mkdirs()
            if (tmp.usableSpace < NEEDED_BYTES) fail("Not enough free space: the first launch needs about ${NEEDED_BYTES / 1_000_000_000 + 1} GB free on the internal storage.")
            val reading = "Reading the game from the XCI (first launch only)"
            progress(0.02f, reading)
            watching(game.length(), { tmp.walkTopDown().filter { it.isFile }.sumOf { it.length() } }, { progress(0.02f + 0.48f * it, reading) }) {
                run(tool, listOf("-k", keys.path, "--disablekeywarns", "-t", "xci", "--securedir=${tmp.path}", xci))
            }
            val base = tmp.listFiles { f -> f.isFile && f.name.endsWith(".nca") && !f.name.endsWith(".cnmt.nca") }?.maxByOrNull { it.length() }
                ?: fail("No game data was found in the XCI.\n(Is it a complete, unmodified dump of the cartridge?)")
            val romfs = File(dir, "romfs.bin")
            val extracting = "Extracting the game files (first launch only)"
            watching(base.length(), { romfs.length() }, { progress(0.5f + 0.49f * it, extracting) }) {
                run(tool, listOf("-k", keys.path, "--disablekeywarns", "-t", "nca", "--exefsdir=${File(dir, "exefs").path}", "--romfs=${romfs.path}", base.path))
            }
            val main = File(dir, "exefs/main")
            val id = if (main.isFile) main.inputStream().use { s -> ByteArray(0x48).also { s.read(it) }.copyOfRange(0x40, 0x48) } else null
            if (id == null || !id.contentEquals(MAIN_BUILD_ID)) {
                dir.deleteRecursively()
                fail("This cartridge's base game is not the version this port was made for.")
            }
            File(dir, "nsmbu-dump.json").writeText(JSONObject().put("romfsBytes", romfs.length()).toString())
        } finally {
            tmp.deleteRecursively()
        }
    }

    /** The archive's NCA is found among the firmware's by asking hactool for each one's title (smallest files first: it is a few MB). */
    private fun systemArchive(ctx: Context, out: File, progress: (Float, String) -> Unit) {
        progress(Float.NaN, "Reading the system's Mii data from your firmware (first launch only)")
        val registered = File(ctx.getExternalFilesDir(null), "nand/system/Contents/registered")
        val ncas = registered.listFiles { f -> f.isFile && f.name.endsWith(".nca") && !f.name.endsWith(".cnmt.nca") }?.sortedBy { it.length() }.orEmpty()
        if (ncas.isEmpty()) fail("The Switch firmware was not found.\nPut the firmware .zip in your BIOS folder (Nebulos Settings), then start the game again.")
        val tool = hactool(ctx)
        val keys = keys(ctx)
        val wanted = Regex("Title ID:\\s*$MII_ARCHIVE", RegexOption.IGNORE_CASE)
        for (nca in ncas) {
            var match = false
            var data = false
            run(tool, listOf("-k", keys.path, "--disablekeywarns", "-t", "nca", nca.path), mustWork = false) { line ->
                if (wanted.containsMatchIn(line)) match = true
                if (line.trimStart().startsWith("Content Type:") && line.trimEnd().endsWith("Data")) data = true
            }
            if (match && data) {
                out.parentFile?.mkdirs()
                val part = File(out.path + ".part")
                run(tool, listOf("-k", keys.path, "--disablekeywarns", "-t", "nca", "--romfs=${part.path}", nca.path))
                if (part.length() == 0L || !part.renameTo(out)) fail("The system's Mii data could not be read from your firmware.")
                return
            }
        }
        fail("The system's Mii data ($MII_ARCHIVE) was not found in the imported firmware.")
    }

    private fun watching(total: Long, done: () -> Long, report: (Float) -> Unit, block: () -> Unit) {
        val running = AtomicBoolean(true)
        val t = thread(name = "nsmbu-progress") {
            while (running.get()) {
                report((done().toFloat() / total.coerceAtLeast(1)).coerceIn(0f, 1f))
                try { Thread.sleep(700) } catch (_: InterruptedException) { }
            }
        }
        try { block() } finally { running.set(false); t.interrupt(); t.join() }
    }

    /** hactool's output holds key values: it is read for what is looked for and never logged. */
    private fun run(exe: File, args: List<String>, mustWork: Boolean = true, onLine: (String) -> Unit = {}) {
        val p = ProcessBuilder(listOf(exe.path) + args).redirectErrorStream(true).start()
        p.inputStream.bufferedReader().useLines { lines -> lines.forEach(onLine) }
        val code = p.waitFor()
        if (code != 0 && mustWork) {
            Log.e(TAG, "hactool exit $code")
            fail("Reading the game files failed (hactool exit $code).")
        }
    }
}
