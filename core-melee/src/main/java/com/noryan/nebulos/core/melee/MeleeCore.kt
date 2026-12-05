package com.noryan.nebulos.core.melee

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Super Smash Bros. Melee (GameCube, NTSC 1.02 = GALE01) via Melee Unlocked's Source Port (github.com/hero88go/melee-unlocked, GPL-3.0): the decompiled game compiled to a native
 * library, NOT an emulator. A one-game core: [isMeleeGameId] claims GALE01 only; PrimeHack (Dolphin) stays selectable per game. The disc may be an ISO or a CISO, played as it is.
 * The game library is built from the player's own game by the Accreator (it is code made from Nintendo's game), never part of the APK.
 */
object MeleeCore : CoreDescriptor {
    override val id = "melee"
    override val displayName = "Melee Unlocked (Source Port)"
    override val systems = setOf(System.GAMECUBE)
    override val version: String get() = "Melee Unlocked 1.0.60 (nebulos patches)"
    override val extensions = setOf("iso", "ciso", "gcm")

    const val EXTRA_ROM_PATH = "nebulos.melee.path"
    const val GAME_TITLE = "Super Smash Bros. Melee"
    const val LIBRARY_NAME = "melee_game"

    /** Raised when the host's calls into the game library change; the Accreator stamps the library it builds with the same id. */
    const val ENGINE_ID = "1"
    const val STATE_UNAVAILABLE_REASON = "Melee (Source Port) uses the game's own memory card saves."

    fun isMeleeGameId(gameId: String?): Boolean = gameId?.uppercase() == "GALE01"

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, MeleeActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
