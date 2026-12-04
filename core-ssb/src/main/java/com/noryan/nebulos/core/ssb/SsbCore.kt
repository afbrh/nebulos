package com.noryan.nebulos.core.ssb

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Super Smash Bros. (Nintendo 64) via BattleShip (JRickey, MIT): the ssb-decomp-re decompilation on libultraship / Fast3D. Assets are extracted from the user's own ROM by Torch
 * on the device (one time); nothing of the game is bundled, and the game's code library (libssb_main.so) is made on the Mac by the Accreator ([StagedGameLibrary]). A native port,
 * NOT an emulator. A ONE-GAME core: [isSmashTitle] claims the N64 game by title (the N64 ROM list has no disc ID); the ROM's SHA-1 is checked when the game starts (US v1.0 or JP).
 * The N64 libretro cores stay selectable per game.
 *
 * Runs in its own `:ssb` process. Own data folder (`files/ssb`), saves in `_Nebulos/ssb-core`.
 */
object SsbCore : CoreDescriptor {
    override val id = "ssb"
    override val displayName = "BattleShip (Super Smash Bros.)"
    override val systems = setOf(System.N64)
    override val version: String get() = "BattleShip (nebulos patches)"
    override val extensions = setOf("z64", "n64", "v64")

    const val EXTRA_ROM_PATH = "nebulos.ssb.path"
    const val GAME_TITLE = "Super Smash Bros."

    /** Raised when the engine's calls into the game library change; the Mac builder stamps the library it builds with the same id. */
    const val ENGINE_ID = "1"
    const val STATE_UNAVAILABLE_REASON = "Super Smash Bros. (BattleShip) uses the game's own save files."

    private val TITLE = Regex("^\\s*super\\s+smash\\s+bros\\.?\\s*([(\\[].*)?$", RegexOption.IGNORE_CASE)
    /** The N64 game only (not Melee, Brawl, Ultimate or the 3DS / Wii U games). */
    fun isSmashTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, SsbActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
