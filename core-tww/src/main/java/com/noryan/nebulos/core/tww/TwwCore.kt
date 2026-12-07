package com.noryan.nebulos.core.tww

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * The Legend of Zelda: The Wind Waker (GameCube) via the zeldaret/tww decompilation compiled natively (PC port WindWaker-PC: Aurora on WebGPU/Dawn, SDL3). NOT an emulator and no
 * recompilation: the code is the decompilation. A ONE-GAME core for the USA disc (GZLE01). Needs the user's own disc image (read in place). Own process `:tww`.
 */
object TwwCore : CoreDescriptor {
    override val id = "tww"
    override val displayName = "Wind Waker (decomp port)"
    override val systems = setOf(System.GAMECUBE)
    override val version: String get() = "WindWaker-PC (USA GZLE01, nebulos Android)"
    override val extensions = setOf("ciso", "iso", "gcm", "rvz", "wia", "gcz")

    const val EXTRA_ROM_PATH = "nebulos.tww.path"
    const val GAME_TITLE = "The Legend of Zelda: The Wind Waker"
    const val STATE_UNAVAILABLE_REASON = "The Wind Waker (decomp port) uses the game's own memory card saves."

    fun isTwwGameId(gameId: String): Boolean = gameId.uppercase() == "GZLE01"

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, TwwActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
