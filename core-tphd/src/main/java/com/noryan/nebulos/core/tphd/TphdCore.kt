package com.noryan.nebulos.core.tphd

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * The Legend of Zelda: Twilight Princess HD (Wii U) as a static recompilation: the game's code translated to native code, NOT an emulator. A ONE-GAME
 * core, recognised by title (a Wii U `.wua` has no cheap title ID); only the USA game version 81 runs (the game checks its program file). The user's
 * `.wua` is unpacked once on first launch. The library holds game code: personal use only.
 */
object TphdCore : CoreDescriptor {
    override val id = "tphd"
    override val displayName = "Twilight Princess HD recomp"
    override val systems = setOf(System.WIIU)
    override val version: String get() = "twilight-princess-hd-recomp 1f208ec (nebulos patches)"
    override val extensions = setOf("wua")

    const val EXTRA_ROM_PATH = "nebulos.tphd.path"
    const val GAME_TITLE = "Twilight Princess HD"
    /** Raised when the engine's calls into the game library change; the Mac builder stamps the library it builds with the same id. */
    const val ENGINE_ID = "1"
    const val TITLE_ID = "000500001019e500_v81"
    const val STATE_UNAVAILABLE_REASON = "Twilight Princess HD (recompiled) uses the game's own saves."

    private val TITLE = Regex("twilight\\W*princess", RegexOption.IGNORE_CASE)
    /** Asked only about Wii U games. */
    fun isTwilightPrincessHdTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, TphdActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
