package com.noryan.nebulos.core.firered

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Pokemon FireRed (Game Boy Advance) via FireRedRecomp on gbarecomp: the game's machine code recompiled to native code. Nothing of
 * the game is bundled: the device recompiles the user's own ROM. A ONE-GAME core: it claims the game by title; the ROM's SHA-1 is checked at start.
 *
 * Runs in its own `:firered` process. Own data folder (`files/firered`), saves in `_Nebulos/firered-core`.
 */
object FireRedCore : CoreDescriptor {
    override val id = "firered"
    override val displayName = "Pokemon FireRed (recomp)"
    override val systems = setOf(System.GBA)
    override val version: String get() = "FireRedRecomp (nebulos patches)"
    override val extensions = setOf("gba")

    /** Raised whenever the engine's calls into the game library change; the Mac builder stamps the library with it (mac-builder/prep_extra.py). */
    const val ENGINE_ID = "1"

    const val EXTRA_ROM_PATH = "nebulos.firered.path"
    const val GAME_TITLE = "Pokemon FireRed"

    private val TITLE = Regex("pok.mon\\W*fire\\W*red", RegexOption.IGNORE_CASE)
    fun isFireRedTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, FireRedActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
