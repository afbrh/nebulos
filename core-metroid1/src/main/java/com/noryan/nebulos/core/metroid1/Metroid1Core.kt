package com.noryan.nebulos.core.metroid1

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Metroid (NES) via MetroidNESRecomp (mstan, PolyForm Noncommercial): the cartridge's 6502 code recompiled ahead of time to native code,
 * running on NESRecomp's cycle runtime. The native code is generated at build time from the user's own USA ROM, so the library holds game code:
 * personal use only, never in a public release. A ONE-GAME core: [isMetroidTitle] claims the first game by title (the NES list has no disc ID); the ROM's
 * checksum is checked when the game starts. The NES libretro cores stay selectable per game.
 *
 * Runs in its own `:metroid1` process. Own data folder (`files/metroid1`), saves in `_Nebulos/metroid1-core`.
 */
object Metroid1Core : CoreDescriptor {
    override val id = "metroid1"
    override val displayName = "MetroidNESRecomp (Metroid)"
    override val systems = setOf(System.NES)
    override val version: String get() = "MetroidNESRecomp 0d8e8d3 (nebulos patches)"
    override val extensions = setOf("nes")

    const val EXTRA_ROM_PATH = "nebulos.metroid1.path"
    const val GAME_TITLE = "Metroid"
    /** Raised when the engine's calls into the game library change; the Mac builder stamps the library it builds with the same id. */
    const val ENGINE_ID = "1"

    // the first game only: the title itself, with nothing but region / revision tags after it (Metroid II, the GBA remakes and hacks with their own names stay with their own cores)
    private val TITLE = Regex("^\\s*metroid\\s*([(\\[].*)?$", RegexOption.IGNORE_CASE)
    fun isMetroidTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, Metroid1Activity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
