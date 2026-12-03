package com.noryan.nebulos.core.zelda1

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * The Legend of Zelda (NES) via LegendOfZeldaNESRecomp (mstan, PolyForm Noncommercial): the cartridge's 6502 code recompiled ahead of time to native code,
 * running on NESRecomp's cycle runtime. The native code is generated at build time from the user's own USA V1.1 ROM, so the library holds game code:
 * personal use only, never in a public release. A ONE-GAME core: [isZeldaTitle] claims the first game by title (the NES list has no disc ID); the ROM's
 * checksum is checked when the game starts. The NES libretro cores stay selectable per game.
 *
 * Runs in its own `:zelda1` process. Own data folder (`files/zelda1`), saves in `_Nebulos/zelda1-core`.
 */
object Zelda1Core : CoreDescriptor {
    override val id = "zelda1"
    override val displayName = "LegendOfZeldaNESRecomp (The Legend of Zelda)"
    override val systems = setOf(System.NES)
    override val version: String get() = "LegendOfZeldaNESRecomp e74111f (nebulos patches)"
    override val extensions = setOf("nes")

    const val EXTRA_ROM_PATH = "nebulos.zelda1.path"
    const val GAME_TITLE = "The Legend of Zelda"
    /** Raised when the engine's calls into the game library change; the Mac builder stamps the library it builds with the same id. */
    const val ENGINE_ID = "1"

    // the first game only: the title itself, with nothing but region / revision tags after it ("Zelda II" and hacks with their own names stay with the emulators)
    private val TITLE = Regex("^\\s*(the\\s+)?legend\\s+of\\s+zelda(,\\s*the)?\\s*([(\\[].*)?$", RegexOption.IGNORE_CASE)
    fun isZeldaTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, Zelda1Activity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
