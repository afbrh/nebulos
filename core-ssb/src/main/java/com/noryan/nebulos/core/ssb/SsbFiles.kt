package com.noryan.nebulos.core.ssb

import android.content.Context
import android.util.Log
import java.io.File
import java.io.FileOutputStream
import java.security.MessageDigest
import java.util.zip.ZipInputStream

/** The game's own folder (`files/ssb`): the bundled shader archive and Torch recipes (unpacked from assets), the ROM check, the extracted `BattleShip.o2r`. */
object SsbFiles {
    private const val TAG = "SsbFiles"
    const val DATA_ZIP = "ssb/ssbdata.zip"
    const val DATA_VERSION = "ssb/ssbdata.version"
    private const val STAMP = ".ssbdata.version"
    const val GAME_ARCHIVE = "BattleShip.o2r"

    /** The ROMs BattleShip can use, by SHA-1 of the big-endian image. */
    val SUPPORTED_ROMS = mapOf(
        "e2929e10fccc0aa84e5776227e798abc07cedabf" to "Super Smash Bros. (US v1.0)",
    )

    fun dataDir(ctx: Context): File = File(ctx.filesDir, "ssb").also { it.mkdirs() }
    fun archive(ctx: Context) = File(dataDir(ctx), GAME_ARCHIVE)
    private fun stamp(ctx: Context) = File(dataDir(ctx), ".ssb-extracted")
    /** The archive counts only with the stamp written after Torch finished cleanly. */
    fun isExtracted(ctx: Context) = archive(ctx).length() > 0 && stamp(ctx).isFile
    fun markExtracted(ctx: Context) { stamp(ctx).writeText("1") }

    /** SHA-1 of the ROM as a big-endian (.z64) image: .n64 / .v64 dumps are converted in memory first. */
    fun sha1(f: File): String {
        val md = MessageDigest.getInstance("SHA-1")
        val head = ByteArray(4)
        f.inputStream().use { it.read(head) }
        val order = when {
            head[0] == 0x80.toByte() && head[1] == 0x37.toByte() -> 0      // z64
            head[0] == 0x37.toByte() && head[1] == 0x80.toByte() -> 1      // v64 (16-bit swapped)
            head[0] == 0x40.toByte() -> 2                                   // n64 (32-bit swapped)
            else -> 0
        }
        f.inputStream().use { i ->
            val buf = ByteArray(1 shl 17)
            while (true) {
                val n = i.read(buf); if (n <= 0) break
                val m = n and 3.inv()
                for (k in 0 until m step 4) {
                    when (order) {
                        1 -> { val a = buf[k]; buf[k] = buf[k + 1]; buf[k + 1] = a; val b = buf[k + 2]; buf[k + 2] = buf[k + 3]; buf[k + 3] = b }
                        2 -> { val a = buf[k]; buf[k] = buf[k + 3]; buf[k + 3] = a; val b = buf[k + 1]; buf[k + 1] = buf[k + 2]; buf[k + 2] = b }
                    }
                }
                md.update(buf, 0, n)
            }
        }
        return md.digest().joinToString("") { "%02x".format(it) }
    }

    /** Unpacks the bundled shader archive (f3d.o2r) and the Torch recipes (config.yml, yamls/) into [dataDir] (again when the bundle changed). Returns an error message or null. */
    fun stageBundled(ctx: Context): String? = try {
        val dir = dataDir(ctx)
        val stamp = File(dir, STAMP)
        val expected = ctx.assets.open(DATA_VERSION).use { it.readBytes().decodeToString() }
        if (stamp.takeIf { it.isFile }?.readText() == expected && File(dir, "f3d.o2r").isFile) null
        else {
            ctx.assets.open(DATA_ZIP).use { input ->
                ZipInputStream(input.buffered()).use { zip ->
                    while (true) {
                        val e = zip.nextEntry ?: break
                        val dest = File(dir, e.name).canonicalFile
                        if (!dest.path.startsWith(dir.canonicalPath + File.separator)) { zip.closeEntry(); continue }
                        if (e.isDirectory) dest.mkdirs() else { dest.parentFile?.mkdirs(); FileOutputStream(dest).use { zip.copyTo(it, 1 shl 17) } }
                        zip.closeEntry()
                    }
                }
            }
            archive(ctx).delete(); stamp(ctx).delete()     // new recipes: the previous archive is stale
            stamp.writeText(expected)
            null
        }
    } catch (t: Throwable) {
        Log.e(TAG, "staging failed", t)
        "Could not unpack the bundled game files: ${t.message}"
    }
}
