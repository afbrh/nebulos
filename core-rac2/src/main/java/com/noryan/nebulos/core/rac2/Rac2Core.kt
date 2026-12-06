package com.noryan.nebulos.core.rac2

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Ratchet & Clank 2 / Going Commando (PS2, 2003) via rac-rs2 (github.com/AsobiCodes/rac-rs2, GPL-3): the disc's PS2 code recompiled to Rust and run natively with a wgpu/Vulkan renderer, NOT an emulator.
 * A ONE-GAME core: the USA v2.00 disc (SCUS-97268) and the European v1.00 one (SCES-51607). The recompiled library is built from the user's own disc on the Mac and holds the game's code:
 * personal use only. Own process `:rac2`, data in `files/rac2` (saves in `files/rac2/player`).
 */
object Rac2Core : CoreDescriptor {
    override val id = "rac2"
    override val displayName = "rac-rs2 (Ratchet & Clank: Going Commando)"
    override val systems = setOf(System.PS2)
    override val version: String get() = "rac-rs2 0.3.0 (nebulos Android)"
    override val extensions = setOf("iso")

    const val EXTRA_ROM_PATH = "nebulos.rac2.path"
    const val GAME_TITLE = "Ratchet & Clank: Going Commando"
    const val STATE_UNAVAILABLE_REASON = "Going Commando (recompiled) uses the game's own memory card saves."

    val SERIALS = setOf("SCUS-97268", "SCES-51607")
    fun isRac2Serial(serial: String?): Boolean = serial?.uppercase()?.replace('_', '-')?.replace(".", "") in SERIALS

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, Rac2Activity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
