package com.noryan.nebulos.core.smb3

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Super Mario Bros. (NES) via SuperMarioBrosNESRecomp (mstan, PolyForm Noncommercial): the cartridge's 6502 code recompiled ahead of time to native code,
 * running on NESRecomp's cycle runtime. The native code is generated at build time from the user's own ROM, so the library holds game code: personal use
 * only, never in a public release. A ONE-GAME core: [isSuperMarioBros3Title] claims the first game by title (the NES list has no disc ID); the ROM's
 * checksum is checked when the game starts. The NES libretro cores stay selectable per game.
 *
 * Runs in its own `:smb3` process. Own data folder (`files/smb3`); the cartridge has no save, only save states.
 */
object Smb3Core : CoreDescriptor {
    override val id = "smb3"
    override val displayName = "NESRecomp (Super Mario Bros. 3)"
    override val systems = setOf(System.NES)
    override val version: String get() = "NESRecomp cycle runtime, Super Mario Bros. 3 (nebulos patches)"
    override val extensions = setOf("nes")

    const val EXTRA_ROM_PATH = "nebulos.smb3.path"
    const val GAME_TITLE = "Super Mario Bros. 3"
    /** Raised when the engine's calls into the game library change; the Mac builder stamps the library it builds with the same id. */
    const val ENGINE_ID = "1"

    // the first game only: the title itself, with nothing but region / revision tags after it ("Super Mario Bros. 3" and others stay with their own engines)
    private val TITLE = Regex("^\\s*super\\s+mario\\s+bros\\.?\\s*3\\s*([(\\[].*)?$", RegexOption.IGNORE_CASE)
    fun isSuperMarioBros3Title(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, Smb3Activity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
