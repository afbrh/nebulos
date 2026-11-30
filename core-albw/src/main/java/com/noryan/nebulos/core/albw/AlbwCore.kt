package com.noryan.nebulos.core.albw

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * The Legend of Zelda: A Link Between Worlds (Nintendo 3DS) as a native port (decompiled game code; no emulation). The port is 32-bit: it runs in a
 * program of its own that Nebulos starts and shows (see [AlbwActivity]). The game's library is not part of the app (see [AlbwFiles]). A ONE-GAME core:
 * [isLinkBetweenWorldsTitle] claims the game by title; the ROM's product code is checked at start.
 *
 * Runs in its own `:albw` process. Saves and the port's save states are in `_Nebulos/albw-core`.
 */
object AlbwCore : CoreDescriptor {
    override val id = "albw"
    override val displayName = "A Link Between Worlds (native port)"
    override val systems = setOf(System.N3DS)
    override val version: String get() = "albw-native-android 5598aa9 (US build, nebulos patches)"
    override val extensions = setOf("cci", "3ds")

    const val EXTRA_ROM_PATH = "nebulos.albw.path"
    const val GAME_TITLE = "A Link Between Worlds"
    const val STATE_UNAVAILABLE_REASON = "Use the game's own save states: L3 + L1 saves, L3 + R1 loads."

    private val TITLE = Regex("link\\W+between\\W+worlds", RegexOption.IGNORE_CASE)
    fun isLinkBetweenWorldsTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, AlbwActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
