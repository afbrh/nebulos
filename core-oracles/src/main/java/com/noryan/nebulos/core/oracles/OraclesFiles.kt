package com.noryan.nebulos.core.oracles

import android.content.Context
import android.graphics.Bitmap
import android.util.Log
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.recomp.RecompSaveData
import java.io.File

/**
 * The port's data folder (`files/oracles`): one folder per game (`ages`, `seasons`, `ages-eu`, `seasons-eu`) with the port's copy of that ROM's
 * data, its states and its logs. The battery saves are in `_Nebulos/oracles-core/saves/<game>/sram.sav` (linked as `saves`).
 */
object OraclesFiles {
    private const val TAG = "OraclesFiles"
    private const val SRAM_SIZE = 8192L

    class Game(val id: String, val rom: File, val data: File, val saves: File)
    class Failure(message: String) : Exception(message)

    fun dataDir(ctx: Context): File = File(ctx.filesDir, "oracles").also { it.mkdirs() }

    /** Checks the ROM and sets up the folders; the port itself reads the ROM into its cache. Blocking. */
    fun prepare(ctx: Context, romFile: File): Game {
        if (!romFile.isFile) throw Failure("The ROM was not found:\n${romFile.path}")
        if (romFile.length() > MAX_ROM) throw Failure(OraclesRom.REFUSAL)
        val id = OraclesRom.game(romFile.readBytes()) ?: throw Failure(OraclesRom.REFUSAL)
        val data = dataDir(ctx)
        val saves = RecompSaveData.link(ctx, "oracles", data, sub = "saves", linkName = "saves")
            ?: File(data, "saves").also { it.mkdirs(); Log.w(TAG, "saves link failed: saves stay in ${it.path}") }
        importEmulatorSave(ctx, romFile, File(saves, "$id/sram.sav"))
        return Game(id, romFile, data, saves)
    }

    /** Once, when this game has no save here yet: a copy of the save the emulator core (since removed) left for the same ROM file. It is only read. */
    private fun importEmulatorSave(ctx: Context, romFile: File, save: File) {
        if (save.exists()) return
        runCatching {
            val folder = SaveRoot.coreSubDir(ctx, "retroarch", "saves")
            val name = romFile.nameWithoutExtension + ".srm"
            val source = listOf(File(folder, "mGBA/$name"), File(folder, "Gambatte/$name"), File(folder, name))
                .filter { it.isFile && it.length() == SRAM_SIZE }.maxByOrNull { it.lastModified() } ?: return
            save.parentFile?.mkdirs()
            val part = File(save.path + ".part")
            source.copyTo(part, overwrite = true)
            part.setLastModified(source.lastModified())
            if (part.renameTo(save)) Log.i(TAG, "copied the emulator's save ${source.path} -> ${save.path}")
        }.onFailure { Log.e(TAG, "save import failed: $it") }
    }

    /** The port's picture of a state (raw RGB, 160 x 144) as a PNG. */
    fun writeThumbnail(raw: File, png: File) {
        val b = raw.readBytes()
        if (b.size != WIDTH * HEIGHT * 3) return
        val pixels = IntArray(WIDTH * HEIGHT) { i ->
            val r = b[i * 3].toInt() and 0xff
            val g = b[i * 3 + 1].toInt() and 0xff
            val bl = b[i * 3 + 2].toInt() and 0xff
            (0xff shl 24) or (r shl 16) or (g shl 8) or bl
        }
        val bitmap = Bitmap.createBitmap(pixels, WIDTH, HEIGHT, Bitmap.Config.ARGB_8888)
        png.parentFile?.mkdirs()
        png.outputStream().use { bitmap.compress(Bitmap.CompressFormat.PNG, 100, it) }
        bitmap.recycle()
    }

    private const val WIDTH = 160
    private const val HEIGHT = 144
    private const val MAX_ROM = 8L shl 20
}
