package com.noryan.nebulos.core.sly

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * The Sly Cooper trilogy (PS2) via SafeHouse (github.com/FridiNaTor1/SafeHouse): native ports built from the ProjectCane Sly 1 port and the Sly 2 / Sly 3 decompilations, NOT an emulator.
 * One core, three games; the disc serial picks the game. SafeHouse installs a game from the user's own disc image (its extractor, first launch only) into the app's private storage and
 * plays it from there. SafeHouse has no license file: personal use only.
 */
object SlyCore : CoreDescriptor {
    override val id = "sly"
    override val displayName = "SafeHouse (Sly Cooper trilogy)"
    override val systems = setOf(System.PS2)
    override val version: String get() = "SafeHouse (nebulos patches)"
    override val extensions = setOf("iso")

    const val EXTRA_ROM_PATH = "nebulos.sly.path"
    const val EXTRA_GAME = "nebulos.sly.game"

    /** Disc serial (SYSTEM.CNF, without dots) -> SafeHouse's game key. */
    val SERIALS = mapOf(
        "SCUS-97198" to "sly1",   // Sly Cooper and the Thievius Raccoonus (USA)
        "SCUS-97316" to "sly2",   // Sly 2: Band of Thieves (USA)
        "SCES-52529" to "sly2",   // Sly 2 (Europe)
        "SCUS-97464" to "sly3",   // Sly 3: Honor Among Thieves (USA)
    )
    val TITLES = mapOf("sly1" to "Sly Cooper and the Thievius Raccoonus", "sly2" to "Sly 2: Band of Thieves", "sly3" to "Sly 3: Honor Among Thieves")

    fun gameOf(serial: String?): String? = serial?.uppercase()?.replace('_', '-')?.replace(".", "")?.let { SERIALS[it] }
    fun isSlySerial(serial: String?): Boolean = gameOf(serial) != null

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent {
        val game = gameOf(request.gameId) ?: "sly1"
        return Intent(ctx, SlyActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra(EXTRA_GAME, game)
            putExtra("nebulos.title", TITLES[game])
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }
    }

    fun register() { CoreRegistry.register(this) }
}
