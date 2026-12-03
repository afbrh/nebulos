package com.noryan.nebulos.core.longshot

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * The Legend of Zelda: Ocarina of Time (Switch 2) through Longshot, a static recompilation: the game's code translated to native code, NOT an
 * emulator. A ONE-GAME core, recognised by title (a `.nup` has no cheap title ID). The game's files are prepared on the Mac and copied to the card
 * (README-longshot.md). The library holds game code: personal use only.
 */
object LongshotCore : CoreDescriptor {
    override val id = "longshot"
    override val displayName = "Ocarina of Time (Longshot)"
    override val systems = setOf(System.SWITCH2)
    override val version: String get() = "Longshot 67efc4d (mac port, nebulos Android)"
    override val extensions = setOf("nup")

    const val EXTRA_ROM_PATH = "nebulos.longshot.path"
    const val GAME_TITLE = "Ocarina of Time"
    /** Raised when the engine\'s calls into the game library change; the Mac builder stamps the library it builds with the same id. */
    const val ENGINE_ID = "1"
    const val STATE_UNAVAILABLE_REASON = "Ocarina of Time (Longshot) uses the game's own saves."

    private val TITLE = Regex("ocarina\\W*of\\W*time", RegexOption.IGNORE_CASE)
    /** Asked only about Switch 2 games: the Nintendo 64 ROM of the same name belongs to Ship of Harkinian. */
    fun isOcarinaSwitch2Title(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, LongshotActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
