package com.noryan.nebulos.core.corruption

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Metroid Prime 3: Corruption (Wii) as a static recompilation (metroprime3staticrecomp): the game's code translated to native code, NOT an emulator. A ONE-GAME
 * core: only the USA disc RM3E01 (revision 0) is accepted; the Trilogy stays with PrimeHack. The user's own disc image (RVZ or ISO) is read in place.
 * The library holds game code: personal use only.
 */
object CorruptionCore : CoreDescriptor {
    override val id = "corruption"
    override val displayName = "Prime 3 recomp (Corruption)"
    override val systems = setOf(System.WII)
    override val version: String get() = "metroprime3staticrecomp 0.1.8 2a57280 (nebulos patches)"
    override val extensions = setOf("iso", "rvz")

    const val EXTRA_ROM_PATH = "nebulos.corruption.path"
    const val GAME_TITLE = "Metroid Prime 3: Corruption"
    /** Raised when the engine\'s calls into the game library change; the Mac builder stamps the library it builds with the same id. */
    const val ENGINE_ID = "1"
    const val STATE_UNAVAILABLE_REASON = "Metroid Prime 3: Corruption (recompiled) uses the game's own saves."

    fun isCorruptionGameId(gameId: String): Boolean = gameId.uppercase() == "RM3E01"

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, CorruptionActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
