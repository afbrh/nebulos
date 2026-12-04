package com.noryan.nebulos.core.emerald

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Pokemon Emerald (Game Boy Advance) via EmeraldRecomp on gbarecomp: the game's machine code recompiled to native code. Nothing of
 * the game is bundled: the device recompiles the user's own ROM. A ONE-GAME core: it claims the game by title; the ROM's SHA-1 is checked at start.
 *
 * Runs in its own `:emerald` process. Own data folder (`files/emerald`), saves in `_Nebulos/emerald-core`.
 */
object EmeraldCore : CoreDescriptor {
    override val id = "emerald"
    override val displayName = "Pokemon Emerald (recomp)"
    override val systems = setOf(System.GBA)
    override val version: String get() = "EmeraldRecomp 0.1.8 (nebulos patches)"
    override val extensions = setOf("gba")

    /** Raised whenever the engine's calls into the game library change; the Mac builder stamps the library with it (mac-builder/prep_extra.py). */
    const val ENGINE_ID = "1"

    const val EXTRA_ROM_PATH = "nebulos.emerald.path"
    const val GAME_TITLE = "Pokemon Emerald"

    private val TITLE = Regex("pok.mon\\W*emerald", RegexOption.IGNORE_CASE)
    fun isEmeraldTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, EmeraldActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
