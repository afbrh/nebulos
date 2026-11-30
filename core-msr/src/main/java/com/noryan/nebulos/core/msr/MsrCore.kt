package com.noryan.nebulos.core.msr

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Metroid: Samus Returns (Nintendo 3DS) as a native port (msr2ds: the game's code recompiled from the user's own dump; no emulation). The port's
 * program is part of Nebulos; the library recompiled from the game is not (see [MsrFiles]). It has its own menu (Select). A ONE-GAME core: the title
 * matcher claims the game.
 *
 * Runs in its own `:msr` process.
 */
object MsrCore : CoreDescriptor {
    override val id = "msr"
    override val displayName = "Samus Returns (native port)"
    override val systems = setOf(System.N3DS)
    override val version: String get() = "msr2ds 2.3.0 (7efa466, nebulos patches)"
    override val extensions = setOf("cci", "3ds", "cxi")

    const val EXTRA_ROM_PATH = "nebulos.msr.path"
    const val GAME_TITLE = "Metroid: Samus Returns"

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, MsrActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
