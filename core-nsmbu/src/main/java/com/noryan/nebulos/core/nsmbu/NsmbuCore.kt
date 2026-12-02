package com.noryan.nebulos.core.nsmbu

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * New Super Mario Bros. U Deluxe (Nintendo Switch) as a native port: the game's own 32-bit ARM code runs on the CPU in a program of its own, with the
 * system services and graphics implemented by the shared Switch runtime built for armv7. NOT an emulator. The picture is 4:3. A ONE-GAME core: the title
 * matcher in GameSpecificCores claims the game; Eden stays selectable per game in the core picker.
 *
 * Own everything: its own process (`:nsmbu`), its own game files (`<external files>/native-dumps/0100EA80032EA000`: exefs/ and romfs.bin of the
 * cartridge's base game), its own data root (`<files>/nsmbu`) and its own saves (`<_Nebulos>/nsmbu-core/save`).
 *
 * Needs the user's own XCI (the base game), prod.keys, and the Switch firmware imported in Nebulos (the game reads its Mii data archive).
 */
object NsmbuCore : CoreDescriptor {
    override val id = "nsmbu"
    override val displayName = "NSMBU Deluxe native port"
    override val systems = setOf(System.SWITCH)
    override val version: String get() = "NSMBU Deluxe 32-bit port (nebulos)"
    override val extensions = setOf("xci")

    const val EXTRA_ROM_PATH = "nebulos.nsmbu.path"
    const val TITLE_ID = "0100EA80032EA000"
    const val GAME_TITLE = "New Super Mario Bros. U Deluxe"
    const val STATE_UNAVAILABLE_REASON = "New Super Mario Bros. U Deluxe (native port) uses the game's own saves."

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, NsmbuActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
