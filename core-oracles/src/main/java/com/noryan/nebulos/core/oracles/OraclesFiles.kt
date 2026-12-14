package com.noryan.nebulos.core.oracles

import android.content.Context
import android.content.res.AssetManager
import android.graphics.Bitmap
import android.util.Log
import com.noryan.nebulos.api.StagedGameLibrary
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.recomp.RecompSaveData
import org.oracles.GameBuilder
import java.io.File

/**
 * The port's data folder (`files/oracles`): one folder per game (`ages`, `seasons`) with the game built from the user's ROM (`libgame.so`), the
 * port's copy of the ROM, its states and its logs. The battery saves are in `_Nebulos/oracles-core/saves/<game>/sram.sav` (linked as `saves`).
 */
object OraclesFiles {
    private const val TAG = "OraclesFiles"
    private const val SRAM_SIZE = 8192L
    /** What the engine expects of a game library. Raise it when the engine's calls into the game change: the Mac builder then builds it again. */
    private const val ENGINE_ID = "1"

    class Game(val id: String, val rom: File, val data: File, val saves: File, val module: File)
    class Failure(message: String) : Exception(message)

    fun dataDir(ctx: Context): File = File(ctx.filesDir, "oracles").also { it.mkdirs() }

    /**
     * Checks the ROM, sets up the folders and, the first time (and after an app update or a new ROM file), builds the game from the ROM. Blocking; the
     * library `orabuild` must be loadable in this process. [building] is told before a build starts.
     */
    fun prepare(ctx: Context, romFile: File, building: () -> Unit): Game {
        if (!romFile.isFile) throw Failure("The ROM was not found:\n${romFile.path}")
        if (romFile.length() > MAX_ROM) throw Failure(OraclesRom.REFUSAL)
        val id = OraclesRom.game(romFile.readBytes()) ?: throw Failure(OraclesRom.REFUSAL)
        val data = dataDir(ctx)
        val saves = RecompSaveData.link(ctx, "oracles", data, sub = "saves", linkName = "saves")
            ?: File(data, "saves").also { it.mkdirs(); Log.w(TAG, "saves link failed: saves stay in ${it.path}") }
        importEmulatorSave(ctx, romFile, File(saves, "$id/sram.sav"))
        // the Accreator builds the game on the Mac and puts it down ready; without one the device builds it itself
        var module = File(data, "$id/libgame.so")
        if (StagedGameLibrary.check(ctx, "oracles-$id", "game", ENGINE_ID, "This game") == null) {
            module = StagedGameLibrary.file(ctx, "oracles-$id", "game")
        } else {
            val stamp = File(data, "$id/built-for.txt")
            val want = "${ctx.packageManager.getPackageInfo(ctx.packageName, 0).lastUpdateTime}:${romFile.length()}:${romFile.lastModified()}:${romFile.path}"
            if (!module.isFile || stamp.takeIf { it.isFile }?.readText() != want) {
                building()
                stamp.delete()
                build(ctx, id, romFile, module)
                stamp.writeText(want)
            }
        }
        return Game(id, romFile, data, saves, module)
    }

    private fun build(ctx: Context, id: String, rom: File, module: File) {
        val assets = File(ctx.cacheDir, "oraclesbuild")
        assets.deleteRecursively()
        unpack(ctx.assets, "oraclesbuild", assets)
        module.parentFile?.mkdirs()
        module.delete()
        val engine = File(ctx.applicationInfo.nativeLibraryDir, "liboracles_main.so")
        val t0 = android.os.SystemClock.elapsedRealtime()
        val error = try {
            GameBuilder.build(rom.path, File(assets, "plan/$id.plan").path, File(assets, "include").path, engine.path, File(assets, "game.c").path, module.path)
        } finally {
            assets.deleteRecursively()
        }
        if (error != null || !module.isFile) throw Failure(error ?: "The game could not be built.")
        Log.i(TAG, "game built in ${android.os.SystemClock.elapsedRealtime() - t0} ms (${module.length()} bytes)")
    }

    private fun unpack(am: AssetManager, from: String, to: File) {
        val names = am.list(from).orEmpty()
        if (names.isNotEmpty()) {
            to.mkdirs()
            for (n in names) unpack(am, "$from/$n", File(to, n))
        } else {
            am.open(from).use { i -> to.outputStream().use { o -> i.copyTo(o) } }
        }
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
