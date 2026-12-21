package com.noryan.nebulos.core.gba

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Every Game Boy, Game Boy Color and Game Boy Advance game, on one core: mGBA (MPL-2.0). The game file is read at run time, so the app holds no game code.
 * Runs in its own `:gba` process. Cartridge saves: `_Nebulos/gba-core/saves/<game>/`.
 */
object GbaCore : CoreDescriptor {
    override val id = "gba"
    override val displayName = "mGBA (Game Boy, Game Boy Color, Game Boy Advance)"
    override val systems = setOf(System.GB, System.GBC, System.GBA)
    override val version: String get() = "mGBA (nebulos)"
    override val extensions = setOf("gb", "gbc", "gba")

    const val EXTRA_ROM_PATH = "nebulos.gba.path"

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, GbaActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", java.io.File(request.romPath).nameWithoutExtension)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
