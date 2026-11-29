package com.noryan.nebulos.core.ph

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * The Legend of Zelda: Phantom Hourglass (Nintendo DS) via phantom-hourglass-recomp (GPL-3.0): the game's ARM9 code statically recompiled, the rest of
 * the DS from melonDS. The game is built on the device from the user's own ROM; nothing from the game is bundled. A ONE-GAME core: it claims the game by
 * title; the ROM's SHA-1 is checked when the game starts. The DS emulator stays selectable per game.
 *
 * Runs in its own `:ph` process. Own data folder (`files/ph`), saves in `_Nebulos/ph-core`.
 */
object PhCore : CoreDescriptor {
    override val id = "ph"
    override val displayName = "PH Recomp (Phantom Hourglass)"
    override val systems = setOf(System.NDS)
    override val version: String get() = "phantom-hourglass-recomp f5be10a (nebulos patches)"
    override val extensions = setOf("nds")

    const val EXTRA_ROM_PATH = "nebulos.ph.path"
    const val GAME_TITLE = "Phantom Hourglass"

    private val TITLE = Regex("phantom\\W*hourglass", RegexOption.IGNORE_CASE)
    fun isPhantomHourglassTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, PhActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
