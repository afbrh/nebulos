package com.noryan.nebulos.core.mpr

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Metroid Prime Remastered (Nintendo Switch) 1.0.0 on PrimeRecomp's runtime: the game's own ARM64 code runs on the CPU, NVN and the system services are
 * implemented by the runtime. NOT an emulator, and no game code is in the app. A ONE-GAME core: [isPrimeRemasteredTitle] claims only this game.
 *
 * Needs the user's own XCI; the first launch extracts it with hactool and the user's own prod.keys. Runs in its own `:mpr` process.
 */
object MprCore : CoreDescriptor {
    override val id = "mpr"
    override val displayName = "PrimeRecomp (Metroid Prime Remastered)"
    override val systems = setOf(System.SWITCH)
    override val version: String get() = "PrimeRecomp 0.1.4 d86293a (nebulos patches)"
    override val extensions = setOf("xci")

    const val EXTRA_ROM_PATH = "nebulos.mpr.path"
    const val TITLE_ID = "010012101468C000"
    const val GAME_TITLE = "Metroid Prime Remastered"
    const val STATE_UNAVAILABLE_REASON = "Metroid Prime Remastered (native port) uses the game's own saves."

    // "Metroid Prime Remastered", or just "Metroid Prime" (bracketed tags allowed): on the Switch that name can only be the Remastered.
    private val TITLE = Regex("metroid\\W*prime(\\W*remaster|\\s*([(\\[].*)?$)", RegexOption.IGNORE_CASE)
    fun isPrimeRemasteredTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, MprActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
