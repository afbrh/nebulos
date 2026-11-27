package com.noryan.nebulos.core.albw

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * The Legend of Zelda: A Link Between Worlds (Nintendo 3DS) as a native port (decompiled game code; no emulation), run by its own app, org.albw.port:
 * the port is 32-bit and cannot live in Nebulos's 64-bit process. Nebulos only starts it. The app reads its own copy of the user's US game
 * (`Android/data/org.albw.port/files/rom.3ds`), keeps its own saves there and has its own menu (L3+R3). A ONE-GAME core: [isLinkBetweenWorldsTitle]
 * claims the game by title; the 3DS emulator stays selectable per game.
 */
object AlbwCore : CoreDescriptor {
    override val id = "albw"
    override val displayName = "ALBW native port (separate app)"
    override val systems = setOf(System.N3DS)
    override val version: String get() = "albw-native-android 5598aa9 (US build, nebulos patches)"
    override val extensions = setOf("cci", "3ds", "cia")

    private const val PACKAGE = "org.albw.port"

    private val TITLE = Regex("link\\W+between\\W+worlds", RegexOption.IGNORE_CASE)
    fun isLinkBetweenWorldsTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent().setClassName(PACKAGE, "$PACKAGE.AlbwActivity").addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)

    fun register() { CoreRegistry.register(this) }
}
