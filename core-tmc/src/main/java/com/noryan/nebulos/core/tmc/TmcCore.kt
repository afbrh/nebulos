package com.noryan.nebulos.core.tmc

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * The Legend of Zelda: The Minish Cap (Game Boy Advance) via MinishCapRecomp on gbarecomp: the game's machine code recompiled to native code. Nothing of
 * the game is bundled: the device recompiles the user's own ROM. A ONE-GAME core: it claims the game by title; the ROM's SHA-1 is checked at start.
 *
 * Runs in its own `:tmc` process. Own data folder (`files/tmc`), saves in `_Nebulos/tmc-core`.
 */
object TmcCore : CoreDescriptor {
    override val id = "tmc"
    override val displayName = "Minish Cap (recomp)"
    override val systems = setOf(System.GBA)
    override val version: String get() = "MinishCapRecomp 47e8dd5 (nebulos patches)"
    override val extensions = setOf("gba")

    const val EXTRA_ROM_PATH = "nebulos.tmc.path"
    const val GAME_TITLE = "The Minish Cap"

    private val TITLE = Regex("minish\\W*cap", RegexOption.IGNORE_CASE)
    fun isMinishCapTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, TmcActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
