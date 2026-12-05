package com.noryan.nebulos.core.gow

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * God of War (PS2, USA, SCUS-97399) via god-of-war-recomp (GPL-3.0): the game's MIPS code statically recompiled to C++ ahead
 * of time and run on a native runtime with an OpenGL ES 3.2 renderer, NOT an emulator of the game's CPU. A one-game core like
 * :core-dusklight: the shell reads the disc serial from `SYSTEM.CNF` ([com.noryan.nebulos.api.Ps2DiscId]) and routes
 * [SERIALS] here by default; ARMSX2 stays selectable per game.
 *
 * Needs the user's own disc image (never bundled). The disc's files are extracted on the Mac and put on the device by the Accreator
 * ([GowData] only checks they are there). Runs in its own `:gow` process ([GowActivity]).
 */
object GowCore : CoreDescriptor {
    override val id = "gow"
    override val displayName = "God of War recomp"
    override val systems = setOf(System.PS2)
    override val version: String get() = BuildConfig.VERSION_NAME
    override val extensions = setOf("iso")

    /** The recompiled game code is specific to this release. */
    val SERIALS = setOf("SCUS-97399")
    const val TITLE = "God of War"
    /** Raised when the engine\'s calls into the game library change; the Mac builder stamps the library it builds with the same id. */
    const val ENGINE_ID = "1"

    const val EXTRA_ROM_PATH = "nebulos.gow.path"
    const val STATE_UNAVAILABLE_REASON = "God of War (recomp) uses the game's own saves."

    fun isGowSerial(serial: String?): Boolean = serial != null && serial in SERIALS

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, GowActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
