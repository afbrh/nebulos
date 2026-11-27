package com.noryan.nebulos.core.mzm

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Metroid: Zero Mission (Game Boy Advance) as a native port of the metroidret/mzm decompilation: the game's C code compiled for the device, no emulator. Data is read from
 * the user's own US ROM; nothing from the game is bundled. A ONE-GAME core, claimed by title (GameSpecificCores); the GBA emulator stays selectable.
 */
object MzmCore : CoreDescriptor {
    override val id = "mzm"
    override val displayName = "Metroid: Zero Mission native port"
    override val systems = setOf(System.GBA)
    override val version: String get() = "metroid-zm-recomp b33c9df (nebulos patches)"
    override val extensions = setOf("gba")

    const val EXTRA_ROM_PATH = "nebulos.mzm.path"
    const val GAME_TITLE = "Metroid: Zero Mission"

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, MzmActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
