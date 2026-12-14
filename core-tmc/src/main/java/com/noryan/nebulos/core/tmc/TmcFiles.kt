package com.noryan.nebulos.core.tmc

import android.content.Context
import android.content.res.AssetManager
import android.util.Log
import com.noryan.nebulos.api.StagedGameLibrary
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.recomp.RecompSaveData
import java.io.File

/**
 * The port's data folder (`files/tmc`): the game built from the user's ROM (`libgame.so`), the settings file, the engine's reports and its log. The
 * cartridge save is `_Nebulos/tmc-core/saves/minishcap.sav` (linked as `saves`).
 */
object TmcFiles {
    private const val TAG = "TmcFiles"
    const val SAVE_NAME = "minishcap.sav"
    const val SAVE_SIZE = 8192L
    /** What the engine expects of a game library. Raise it when the engine's calls into the game change: the Mac builder then builds it again. */
    const val ENGINE_ID = "1"

    class Game(val rom: File, val data: File, val save: File, val module: File, val settings: File)

    class Failure(message: String) : Exception(message)

    fun dataDir(ctx: Context): File = File(ctx.filesDir, "tmc").also { it.mkdirs() }

    /**
     * Off the main thread: the ROM is checked, the saves folder linked and the game built if this app version has not built it from this ROM yet.
     * [building] is called before a build.
     */
    fun prepare(ctx: Context, romFile: File, building: () -> Unit): Game {
        if (!romFile.isFile || !romFile.canRead()) throw Failure("The ROM could not be read.")
        if (romFile.length() != TmcRom.SIZE || !TmcRom.isSupported(romFile.readBytes())) throw Failure(TmcRom.REFUSAL)
        val data = dataDir(ctx)
        val saves = RecompSaveData.link(ctx, "tmc", data, sub = "saves", linkName = "saves")
            ?: File(data, "saves").also { it.mkdirs(); Log.w(TAG, "saves link failed: saves stay in ${it.path}") }
        val save = File(saves, SAVE_NAME)
        importEmulatorSave(ctx, romFile, save)
        val settings = File(data, "game.toml")
        ctx.assets.open("tmc/game.toml").use { i -> settings.outputStream().use { o -> i.copyTo(o) } }
        // the Accreator builds the game on the Mac and puts it down ready; without one the device builds it itself
        var module = File(data, "libgame.so")
        if (StagedGameLibrary.check(ctx, "tmc", "game", ENGINE_ID, "The Minish Cap") == null) {
            module = StagedGameLibrary.file(ctx, "tmc", "game")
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
        return Game(romFile, data, save, module, settings)
    }

    private fun build(ctx: Context, rom: File, data: File, module: File) {
        val assets = File(ctx.cacheDir, "tmcbuild")
        assets.deleteRecursively()
        unpack(ctx.assets, "tmcbuild", assets)
        module.delete()
        val engine = File(ctx.applicationInfo.nativeLibraryDir, "libminish_main.so")
        val t0 = android.os.SystemClock.elapsedRealtime()
        val error = try {
            TmcBuilder.build(rom.path, File(assets, "symbols/minishcap.toml").path, File(assets, "symbols/minishcap_reviewed.toml").path,
                File(assets, "include").path, File(data, "build").path, engine.path, module.path)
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

    /** Once, when the game has no save here yet: a copy of the save the emulator core (since removed) left for the same ROM file. It is only read. */
    private fun importEmulatorSave(ctx: Context, romFile: File, save: File) {
        if (save.exists()) return
        runCatching {
            val folder = SaveRoot.coreSubDir(ctx, "retroarch", "saves")
            val name = romFile.nameWithoutExtension + ".srm"
            val source = listOf(File(folder, "mGBA/$name"), File(folder, name))
                .filter { it.isFile && it.length() >= SAVE_SIZE }.maxByOrNull { it.lastModified() } ?: return
            save.parentFile?.mkdirs()
            val part = File(save.path + ".part")
            part.writeBytes(source.readBytes().copyOf(SAVE_SIZE.toInt()))
            part.setLastModified(source.lastModified())
            if (part.renameTo(save)) Log.i(TAG, "copied the emulator's save ${source.path} -> ${save.path}")
        }.onFailure { Log.e(TAG, "save import failed: $it") }
    }
}
