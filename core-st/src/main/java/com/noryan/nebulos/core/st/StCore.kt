package com.noryan.nebulos.core.st

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * The Legend of Zelda: Spirit Tracks (Nintendo DS) via spirit-tracks-recomp (GPL-3.0): the game's ARM9 code statically recompiled, the rest of
 * the DS from melonDS. The game is built on the device from the user's own ROM; nothing from the game is bundled. A ONE-GAME core: it claims the game by
 * title; the ROM's SHA-1 is checked when the game starts.
 *
 * Runs in its own `:st` process. Own data folder (`files/st`), saves in `_Nebulos/st-core`.
 */
object StCore : CoreDescriptor {
    override val id = "st"
    override val displayName = "ST Recomp (Spirit Tracks)"
    override val systems = setOf(System.NDS)
    override val version: String get() = "spirit-tracks-recomp 6cc87d9 (nebulos patches)"
    override val extensions = setOf("nds")

    const val EXTRA_ROM_PATH = "nebulos.st.path"
    const val GAME_TITLE = "Spirit Tracks"

    private val TITLE = Regex("spirit\\W*tracks", RegexOption.IGNORE_CASE)
    fun isSpiritTracksTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, StActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
