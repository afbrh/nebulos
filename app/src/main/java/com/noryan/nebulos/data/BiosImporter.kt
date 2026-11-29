package com.noryan.nebulos.data

import android.content.Context
import com.noryan.nebulos.data.FolderSearch.isPs1Bios
import com.noryan.nebulos.data.FolderSearch.isRetroBios
import com.noryan.nebulos.data.FolderSearch.isSwitchFirmwareZip
import com.noryan.nebulos.data.FolderSearch.isSwitchKeys
import java.io.File

/**
 * Copies the user's own BIOS / keys / firmware from the chosen BIOS folder into the places the cores read them. Copy only:
 * the source is never touched. Idempotent: a destination that is already there and not older than its source is left alone
 * (never overwritten with older data), and Switch firmware is only extracted when none is installed.
 * Result lines are quiet status text for Settings.
 */
object BiosImporter {
    data class Result(val lines: List<String>, val changed: Boolean)

    /** Files under [dir] (3 levels). */
    private fun files(dir: File, depth: Int = 0, out: MutableList<File> = ArrayList()): List<File> {
        for (k in dir.listFiles().orEmpty().sortedBy { it.name.lowercase() }) {
            if (k.isDirectory) { if (depth < 2 && !k.name.startsWith(".")) files(k, depth + 1, out) } else out += k
        }
        return out
    }

    /** True when [dest] exists, has the same size or is newer than [src]: nothing to do. */
    internal fun upToDate(src: File, dest: File) =
        dest.isFile && dest.length() > 0 && dest.lastModified() >= src.lastModified()

    private fun copy(src: File, dest: File): Boolean {
        if (upToDate(src, dest)) return false
        dest.parentFile?.mkdirs()
        val tmp = File(dest.parentFile, dest.name + ".part")
        return runCatching {
            src.inputStream().use { i -> tmp.outputStream().use { o -> i.copyTo(o, 1 shl 20) } }
            tmp.setLastModified(src.lastModified())
            if (dest.exists()) dest.delete()
            tmp.renameTo(dest)
        }.getOrDefault(false).also { if (!it) tmp.delete() }
    }

    fun import(ctx: Context, biosDir: File): Result {
        val lines = ArrayList<String>(); var changed = false
        if (!biosDir.isDirectory) return Result(listOf("BIOS FOLDER NOT READABLE"), false)
        val all = files(biosDir)

        // ---- Switch keys + firmware -> where the Switch cores read them
        val keys = all.firstOrNull { isSwitchKeys(it) && it.name.equals("prod.keys", true) }
        if (keys != null) {
            val dest = SwitchFiles.keysFile(ctx)
            val did = copy(keys, dest); changed = changed || did
            lines += "SWITCH KEYS: " + if (did) "IMPORTED" else "OK"
            all.firstOrNull { isSwitchKeys(it) && it.name.equals("title.keys", true) }?.let { t ->
                File(dest.parentFile, "title.keys").let { copy(t, it) }
            }
        } else lines += "SWITCH KEYS: NOT FOUND"
        if (SwitchFiles.isFirmwareImported(ctx)) lines += "SWITCH FIRMWARE: OK"
        else {
            val zip = all.filter(::isSwitchFirmwareZip).maxByOrNull { it.lastModified() }
            val ncaDir = firmwareFolder(biosDir)
            when {
                zip != null -> {
                    val ok = SwitchFiles.importFirmware(ctx, zip)
                    changed = changed || ok
                    lines += "SWITCH FIRMWARE: " + if (ok) "IMPORTED ${zip.name}" else "FAILED (${zip.name})"
                }
                ncaDir != null -> {
                    val dest = SwitchFiles.firmwareDir(ctx).also { it.mkdirs() }
                    var n = 0
                    for (f in ncaDir.listFiles().orEmpty()) if (f.name.endsWith(".nca") && copy(f, File(dest, f.name))) n++
                    changed = changed || n > 0
                    lines += "SWITCH FIRMWARE: " + if (n > 0) "IMPORTED $n FILES" else "FAILED"
                }
                else -> lines += "SWITCH FIRMWARE: NOT FOUND"
            }
        }

        // ---- DS / DSi BIOS, firmware and NAND -> WatermelonDS
        lines += CoreSetup.dsBiosImport(ctx, all).also { if (it.any { l -> "IMPORTED" in l }) changed = true }

        // ---- PS1 + other libretro BIOS -> RetroArch system dir
        val sysDir = File(ctx.getExternalFilesDir(null) ?: ctx.filesDir, "retroarch/system")
        val ra = all.filter { isPs1Bios(it) || isRetroBios(it) }
        if (ra.isNotEmpty()) {
            var n = 0
            for (f in ra) if (copy(f, File(sysDir, f.name))) { n++; changed = true }
            lines += "CONSOLE BIOS: " + if (n > 0) "IMPORTED $n OF ${ra.size}" else "${ra.size} OK"
        }
        return Result(lines, changed)
    }

    /** A folder directly holding >= 3 `.nca` files (extracted firmware), up to 2 levels down. */
    private fun firmwareFolder(dir: File, depth: Int = 0): File? {
        if (dir.listFiles { f -> f.isFile && f.name.endsWith(".nca") }.orEmpty().size >= 3) return dir
        if (depth >= 2) return null
        return dir.listFiles { f -> f.isDirectory && !f.name.startsWith(".") }.orEmpty().firstNotNullOfOrNull { firmwareFolder(it, depth + 1) }
    }
}
