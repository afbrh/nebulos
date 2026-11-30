package com.noryan.nebulos.core.zelda2

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Zelda II: The Adventure of Link (NES) on NESRecomp's cycle runtime: the cartridge's 6502 code recompiled to native code. Nothing of the game is
 * bundled: the device recompiles the user's own ROM. A ONE-GAME core: it claims the game by title; the ROM's checksum is checked when it starts.
 * The NES libretro cores stay selectable per game.
 *
 * Runs in its own `:zelda2` process. Own data folder (`files/zelda2`), saves in `_Nebulos/zelda2-core`.
 */
object Zelda2Core : CoreDescriptor {
    override val id = "zelda2"
    override val displayName = "Zelda II (recomp)"
    override val systems = setOf(System.NES)
    override val version: String get() = "NESRecomp 1eb733f (nebulos patches)"
    override val extensions = setOf("nes")

    const val EXTRA_ROM_PATH = "nebulos.zelda2.path"
    const val GAME_TITLE = "Zelda II: The Adventure of Link"

    // "Zelda II", "Zelda 2", or the subtitle on its own; region and revision tags may follow
    private val TITLE = Regex("zelda\\W*(ii|2)\\b|zelda\\b.*\\badventure\\W+of\\W+link", RegexOption.IGNORE_CASE)
    fun isZelda2Title(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, Zelda2Activity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
