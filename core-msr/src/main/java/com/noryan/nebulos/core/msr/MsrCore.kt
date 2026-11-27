package com.noryan.nebulos.core.msr

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Metroid: Samus Returns (Nintendo 3DS) as a native port (msr2ds: the game's code recompiled from the user's own dump; no emulation), run by its own
 * app. Nebulos only starts it, straight into the game ("--direct"). The app reads its own copy of the user's US game and its own recompiled code
 * (`Android/data/io.github.gminustwo.msrnative/files/user`), keeps its own saves there and has its own menu (Select). A ONE-GAME core: the title
 * matcher in GameSpecificCores claims the game; the 3DS emulator stays selectable per game.
 */
object MsrCore : CoreDescriptor {
    override val id = "msr"
    override val displayName = "Samus Returns native port (separate app)"
    override val systems = setOf(System.N3DS)
    override val version: String get() = "msr2ds 2.3.0 (7efa466, nebulos patches)"
    override val extensions = setOf("cci", "3ds", "cxi")

    private const val PACKAGE = "io.github.gminustwo.msrnative"

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent().setClassName(PACKAGE, "$PACKAGE.MsrActivity")
            .putExtra("$PACKAGE.ARGS", arrayOf("--direct"))
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)

    fun register() { CoreRegistry.register(this) }
}
