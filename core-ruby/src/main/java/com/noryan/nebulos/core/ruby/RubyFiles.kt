package com.noryan.nebulos.core.ruby

import android.content.Context
import android.util.Log
import com.noryan.nebulos.api.StagedGameLibrary
import com.noryan.nebulos.recomp.RecompSaveData
import java.io.File

/**
 * The port's data folder (`files/ruby`): the game built from the user's ROM (`libgame.so`), the settings file, the engine's reports and its log. The
 * cartridge save is `_Nebulos/ruby-core/saves/ruby.sav` (linked as `saves`).
 */
object RubyFiles {
    private const val TAG = "RubyFiles"
    const val SAVE_NAME = "ruby.sav"
    const val SAVE_SIZE = 131072L

    class Game(val rom: File, val data: File, val save: File, val module: File, val settings: File)

    class Failure(message: String) : Exception(message)

    fun dataDir(ctx: Context): File = File(ctx.filesDir, "ruby").also { it.mkdirs() }

    /**
     * Off the main thread: the ROM is checked, the saves folder linked and the game built if this app version has not built it from this ROM yet.
     * [building] is not used (the game is built on the Mac).
     */
    fun prepare(ctx: Context, romFile: File, building: () -> Unit): Game {
        if (!romFile.isFile || !romFile.canRead()) throw Failure("The ROM could not be read.")
        if (romFile.length() != RubyRom.SIZE || !RubyRom.isSupported(romFile.readBytes())) throw Failure(RubyRom.REFUSAL)
        val data = dataDir(ctx)
        val saves = RecompSaveData.link(ctx, "ruby", data, sub = "saves", linkName = "saves")
            ?: File(data, "saves").also { it.mkdirs(); Log.w(TAG, "saves link failed: saves stay in ${it.path}") }
        val save = File(saves, SAVE_NAME)
        val settings = File(data, "game.toml")
        ctx.assets.open("ruby/game.toml").use { i -> settings.outputStream().use { o -> i.copyTo(o) } }
        File(data, "config").mkdirs()
        ctx.assets.open("ruby/config/ruby_usa.toml").use { i -> File(data, "config/ruby_usa.toml").outputStream().use { o -> i.copyTo(o) } }
        // the game's code: made on the Mac from the player's ROM (Accreator) and taken in from the staged folder
        StagedGameLibrary.check(ctx, "ruby", "game", RubyCore.ENGINE_ID, "Pokemon Ruby")?.let { throw Failure(it) }
        val module = StagedGameLibrary.file(ctx, "ruby", "game")
        return Game(romFile, data, save, module, settings)
    }
}
