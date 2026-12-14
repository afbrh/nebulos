package com.noryan.nebulos.core.st

import android.content.Context
import android.content.res.AssetManager
import android.util.Log
import com.noryan.nebulos.api.StagedGameLibrary
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.recomp.RecompSaveData
import com.strecomp.st.GameBuilder
import java.io.File

/**
 * The game's own folder (`files/st`): a copy of the user's ROM (`rom/<code>.nds`), the game built from it (`game/libst_game.so`), save states and logs.
 * `saves` (the cartridge save) is a link into `_Nebulos/st-core`.
 */
object StFiles {
    /** What the engine expects of a game library. Raise it when the engine's calls into the game change: the Mac builder then builds it again. */
    private const val ENGINE_ID = "1"
    private const val TAG = "StFiles"

    class Game(val rom: File, val module: File, val save: File, val data: File)
    class Failure(message: String) : Exception(message)

    fun dataDir(ctx: Context): File = File(ctx.filesDir, "st").also { it.mkdirs() }

    /** A newer app (its runtime and recompiler) builds the game again, and so does a different ROM file. */
    private fun stampText(ctx: Context, rom: File): String =
        "${ctx.packageManager.getPackageInfo(ctx.packageName, 0).lastUpdateTime}:${rom.length()}:${rom.lastModified()}:${rom.path}"

    /**
     * Makes sure the game is built from [romFile]. Blocking (a first launch reads and recompiles the ROM); [progress] gets 0..1.
     * The library `stbuild` must be loadable in this process.
     */
    fun prepare(ctx: Context, romFile: File, progress: (Float, String) -> Unit): Game {
        if (!romFile.isFile) throw Failure("The ROM was not found:\n${romFile.path}")
        val data = dataDir(ctx)
        val saves = RecompSaveData.link(ctx, "st", data, sub = "saves", linkName = "saves")
            ?: File(data, "saves").also { it.mkdirs(); Log.w(TAG, "saves link failed: saves stay in ${it.path}") }
        // the Accreator builds the game on the Mac and puts it down ready; without one the device builds it itself
        val ready = StagedGameLibrary.check(ctx, "st", "st_game", ENGINE_ID, "Spirit Tracks") == null
        val module = if (ready) StagedGameLibrary.file(ctx, "st", "st_game") else File(data, "game/libst_game.so")
        val stamp = File(data, "game/built-for.txt")
        val codeFile = File(data, "game/code.txt").also { it.parentFile?.mkdirs() }
        val want = stampText(ctx, romFile)
        var code = codeFile.takeIf { it.isFile }?.readText()?.trim()
        val built = ready || (module.isFile && stamp.takeIf { it.isFile }?.readText() == want)
        if (code == null || !built || !File(data, "rom/$code.nds").isFile) {
            progress(0.02f, "First launch: reading the ROM")
            stamp.delete()
            if (romFile.length() > MAX_ROM) throw Failure("This file is too large to be a DS game.")
            val bytes = romFile.readBytes()
            val match = StRom.match(bytes) ?: throw Failure(StRom.refusal(bytes))
            code = match.code
            val copy = File(data, "rom/$code.nds").also { it.parentFile?.mkdirs() }
            val part = File(copy.path + ".part")
            part.writeBytes(bytes)
            if (!part.renameTo(copy)) throw Failure("Could not copy the ROM into the game's folder.")
            Log.i(TAG, "ROM ${match.sha1} (${match.config})" + if (match.cleared) ", unused header area cleared in the copy" else "")
            if (!ready) build(ctx, copy, match.config, module, progress)
            codeFile.writeText(code)
            if (!ready) stamp.writeText(want)
        }
        val save = File(saves, "$code.sav")
        importEmulatorSave(ctx, romFile, save)
        return Game(File(data, "rom/$code.nds"), module, save, data)
    }

    private fun build(ctx: Context, rom: File, config: String, module: File, progress: (Float, String) -> Unit) {
        val assets = File(dataDir(ctx), "stbuild")
        val work = File(ctx.cacheDir, "stbuild-work")
        assets.deleteRecursively()
        unpack(ctx.assets, "stbuild", assets)
        // The builder reads one release's addresses from assets/config.
        if (!File(assets, "configs/$config").renameTo(File(assets, "config"))) throw Failure("The recompiler's file for this release is missing.")
        module.parentFile?.mkdirs()
        module.delete()
        val t0 = android.os.SystemClock.elapsedRealtime()
        var done = false
        val watcher = Thread {
            while (!done) {
                val p = GameBuilder.progress()
                progress(0.05f + 0.93f * (p / 100f), "First launch: building the game ($p%)")
                try { Thread.sleep(300) } catch (_: InterruptedException) { return@Thread }
            }
        }.also { it.isDaemon = true; it.start() }
        val error = try {
            GameBuilder.build(rom.path, assets.path, module.path, work.path, null, true)
        } finally {
            done = true
            watcher.interrupt()
            assets.deleteRecursively()
            work.deleteRecursively()
        }
        if (error != null || !module.isFile) throw Failure(error ?: "The game could not be built.")
        Log.i(TAG, "game built in ${android.os.SystemClock.elapsedRealtime() - t0} ms (${module.length()} bytes)")
    }

    /** Once, when this core has no save yet: a copy of the save the DS emulator core (since removed) left for the same ROM file. It is only read. */
    private fun importEmulatorSave(ctx: Context, romFile: File, save: File) {
        if (save.exists()) return
        runCatching {
            val source = File(SaveRoot.coreSubDir(ctx, "watermelonds", "saves"), romFile.nameWithoutExtension + ".sav")
            if (!source.isFile || source.length() == 0L) return
            save.parentFile?.mkdirs()
            val part = File(save.path + ".part")
            source.copyTo(part, overwrite = true)
            if (part.renameTo(save)) Log.i(TAG, "copied the emulator's save ${source.path} -> ${save.path}")
        }.onFailure { Log.e(TAG, "save import failed: $it") }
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

    private const val MAX_ROM = 256L shl 20
}
