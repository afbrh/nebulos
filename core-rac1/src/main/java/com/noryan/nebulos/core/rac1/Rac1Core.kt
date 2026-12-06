package com.noryan.nebulos.core.rac1

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Ratchet & Clank (PS2, 2002) via rac-rs (github.com/AsobiCodes/rac-rs, GPL-3): the disc's PS2 code recompiled to Rust and run natively with a wgpu/Vulkan renderer, NOT an emulator.
 * A ONE-GAME core: the USA disc (SCUS-97199) and the European one (SCES-50916). The recompiled library is built from the user's own disc on the Mac and holds the game's code:
 * personal use only. Own process `:rac1`, data in `files/rac1` (saves in `files/rac1/player`).
 */
object Rac1Core : CoreDescriptor {
    override val id = "rac1"
    override val displayName = "rac-rs (Ratchet & Clank)"
    override val systems = setOf(System.PS2)
    override val version: String get() = "rac-rs 0.6.0 (nebulos Android)"
    override val extensions = setOf("iso")

    const val EXTRA_ROM_PATH = "nebulos.rac1.path"
    const val GAME_TITLE = "Ratchet & Clank"
    const val STATE_UNAVAILABLE_REASON = "Ratchet & Clank (recompiled) uses the game's own memory card saves."

    val SERIALS = setOf("SCUS-97199", "SCES-50916")
    fun isRac1Serial(serial: String?): Boolean = serial?.uppercase()?.replace('_', '-')?.replace(".", "") in SERIALS

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, Rac1Activity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
