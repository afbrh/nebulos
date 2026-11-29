package com.noryan.nebulos.data

import android.content.Context
import java.io.File
import java.util.zip.ZipInputStream

/**
 * Where the Switch cores read the files Nebulos must never ship: the user's own prod.keys (+ optional title.keys) under
 * `<externalFilesDir>/keys/` and firmware under `<externalFilesDir>/nand/system/Contents/registered`. Pure file operations.
 */
object SwitchFiles {
    private fun userDir(ctx: Context): File = ctx.getExternalFilesDir(null) ?: ctx.filesDir

    fun keysFile(ctx: Context) = File(userDir(ctx), "keys/prod.keys")
    fun firmwareDir(ctx: Context) = File(userDir(ctx), "nand/system/Contents/registered")

    fun isFirmwareImported(ctx: Context) = firmwareDir(ctx).list()?.any { it.endsWith(".nca") } == true

    /** Unpacks a firmware .zip (a flat list of .nca) into [firmwareDir]; false (nothing changed) for any other kind of zip. */
    fun importFirmware(ctx: Context, zip: File): Boolean = runCatching<Boolean> {
        val tmp = File(ctx.cacheDir, "switch_fw").also { it.deleteRecursively(); it.mkdirs() }
        var count = 0
        ZipInputStream(zip.inputStream().buffered()).use { z ->
            while (true) {
                val e = z.nextEntry ?: break
                if (e.isDirectory) continue
                val name = e.name.substringAfterLast('/')
                if (!name.endsWith(".nca")) { tmp.deleteRecursively(); return false }
                File(tmp, name).outputStream().use { z.copyTo(it) }
                count++
            }
        }
        if (count == 0) return false
        val dest = firmwareDir(ctx)
        dest.deleteRecursively(); dest.mkdirs()
        tmp.copyRecursively(dest, overwrite = true)
        tmp.deleteRecursively()
        true
    }.getOrDefault(false)
}
