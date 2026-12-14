package com.noryan.nebulos.core.zelda2

import android.content.Context
import android.content.res.AssetManager
import android.util.Log
import com.noryan.nebulos.api.StagedGameLibrary
import com.noryan.nebulos.recomp.RecompSaveData
import java.io.File

/**
 * The game's own folder (`files/zelda2`): the game built from the user's ROM (`libgame.so`) and the runtime's settings file. The cartridge save is
 * `_Nebulos/zelda2-core/saves/zelda2.sav` (linked as `saves`).
 */
object Zelda2Files {
    /** What the engine expects of a game library. Raise it when the engine's calls into the game change: the Mac builder then builds it again. */
    private const val ENGINE_ID = "1"
    private const val TAG = "Zelda2Files"
    const val INI = "config.ini"
    const val SAVE_NAME = "zelda2.sav"

    class Game(val rom: File, val data: File, val save: File, val module: File)

    class Failure(message: String) : Exception(message)

    fun dataDir(ctx: Context): File = File(ctx.filesDir, "zelda2").also { it.mkdirs() }

    /**
     * Off the main thread: the ROM is checked, the saves folder linked and the game built if this app version has not built it from this ROM yet.
     * [building] is called before a build.
     */
    fun prepare(ctx: Context, romFile: File, building: () -> Unit): Game {
        if (!romFile.isFile || !romFile.canRead()) throw Failure("The ROM could not be read.")
        if (romFile.length() != Zelda2Rom.SIZE || !Zelda2Rom.isSupported(romFile.readBytes())) throw Failure(Zelda2Rom.REFUSAL)
        val data = dataDir(ctx)
        val saves = RecompSaveData.link(ctx, "zelda2", data, sub = "saves", linkName = "saves")
            ?: File(data, "saves").also { it.mkdirs(); Log.w(TAG, "saves link failed: saves stay in ${it.path}") }
        // the Accreator builds the game on the Mac and puts it down ready; without one the device builds it itself
        var module = File(data, "libgame.so")
        if (StagedGameLibrary.check(ctx, "zelda2", "game", ENGINE_ID, "Zelda II") == null) {
            module = StagedGameLibrary.file(ctx, "zelda2", "game")
        } else {
            val stamp = File(data, "built-for.txt")
            val want = "${ctx.packageManager.getPackageInfo(ctx.packageName, 0).lastUpdateTime}:${romFile.length()}:${romFile.lastModified()}:${romFile.path}"
            if (!module.isFile || stamp.takeIf { it.isFile }?.readText() != want) {
                building()
                stamp.delete()
                build(ctx, romFile, data, module)
                stamp.writeText(want)
            }
        }
        return Game(romFile, data, File(saves, SAVE_NAME), module)
    }

    private fun build(ctx: Context, rom: File, data: File, module: File) {
        val assets = File(ctx.cacheDir, "zelda2build")
        assets.deleteRecursively()
        unpack(ctx.assets, "zelda2build", assets)
        module.delete()
        val engine = File(ctx.applicationInfo.nativeLibraryDir, "libzelda2_main.so")
        val t0 = android.os.SystemClock.elapsedRealtime()
        val error = try {
            Zelda2Builder.build(rom.path, File(assets, "game.toml").path, File(assets, "cyc_seeds.txt").path, File(assets, "include").path,
                File(assets, "program_table.c").path, File(data, "build").path, engine.path, module.path)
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
}
