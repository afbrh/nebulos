package com.noryan.nebulos.core.nsmbw

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * New Super Mario Bros. Wii (Wii) via the NSMBW static recompilation: the game's PowerPC code translated to C++, run natively with Aurora (Dawn/Vulkan) for the
 * graphics. A ONE-GAME core: [isNsmbwGameId] claims the USA disc (SMNE01; revision 2 is the one the library is built for, checked when the game starts).
 * Needs the user's own disc image (never bundled): the contents are extracted on the device on first launch. Own process `:nsmbw`, data in `files/nsmbw`.
 * The library holds the game's recompiled code: personal use only.
 */
object NsmbwCore : CoreDescriptor {
    override val id = "nsmbw"
    override val displayName = "NSMBW recomp (New Super Mario Bros. Wii)"
    override val systems = setOf(System.WII)
    override val version: String get() = "NSMBWCompiled 0.3.1 (USA rev 2, nebulos Android)"
    override val extensions = setOf("rvz", "wbfs", "iso", "wia", "ciso", "gcz")

    const val EXTRA_ROM_PATH = "nebulos.nsmbw.path"
    const val GAME_TITLE = "New Super Mario Bros. Wii"
    const val STATE_UNAVAILABLE_REASON = "New Super Mario Bros. Wii (recompiled) uses the game's own saves."

    private val GAME_IDS = setOf("SMNE01")
    fun isNsmbwGameId(gameId: String): Boolean = gameId.uppercase() in GAME_IDS

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, NsmbwActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
