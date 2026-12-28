package com.noryan.nebulos.core.fsw

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * The Legend of Zelda: Four Swords (the GBA cartridge "A Link to the Past & Four Swords", US) recompiled by Pedestal on GBARecomp. Four Swords needs one GBA per player,
 * so two virtual GBAs run on one emulated cable and the player drives one Link at a time (L/R swaps). Data is read from the player's own ROM; the library holds
 * code made from it, so it is built on the Mac and never bundled. A ONE-GAME core claimed by title (GameSpecificCores).
 */
object FswCore : CoreDescriptor {
    override val id = "fsw"
    override val displayName = "Four Swords (Pedestal recomp)"
    override val systems = setOf(System.GBA)
    override val version: String get() = "Pedestal 9a940d3 on GBARecomp (nebulos host)"
    override val extensions = setOf("gba")

    const val EXTRA_ROM_PATH = "nebulos.fsw.path"
    const val GAME_TITLE = "The Legend of Zelda: Four Swords"

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, FswActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
