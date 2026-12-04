package com.noryan.nebulos.core.swsh

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Pokemon Shield (Nintendo Switch, 1.3.2) on the Odyssey/TOTKDroid native runtime: the game's own ARM64 code runs on the CPU, NVN and the system services are
 * implemented by the runtime. NOT an emulator. A ONE-GAME core: [isPokemonShieldTitle] claims only Pokemon Shield; Eden stays selectable per game in the core picker.
 *
 * Own everything: its own process (`:swsh`), its own game files (`<external files>/native-dumps/01008DB008C2C000` for the ExeFS, and the 7 GB RomFS next to the cartridge's
 * volume under `Nebulos-gamedata/01008DB008C2C000`), its own data root (`<files>/swsh`) and its own saves (`<_Nebulos>/swsh-core/save`). Nothing is shared with Odyssey or any other game.
 *
 * Needs the user's own XCI that carries the 1.3.2 update (the cartridge image normally does) and the user's own prod.keys.
 */
object SwshCore : CoreDescriptor {
    override val id = "swsh"
    override val displayName = "Pokemon Shield runtime (swsh)"
    override val systems = setOf(System.SWITCH)
    override val version: String get() = "Pokemon Shield 1.3.2 on the Odyssey runtime (nebulos patches)"
    override val extensions = setOf("xci")

    const val EXTRA_ROM_PATH = "nebulos.swsh.path"
    const val TITLE_ID = "01008DB008C2C000"
    const val GAME_TITLE = "Pokemon Shield"
    const val STATE_UNAVAILABLE_REASON = "Pokemon Shield (native port) uses the game's own saves."

    private val TITLE = Regex("pok.mon\\W*shield", RegexOption.IGNORE_CASE)
    fun isPokemonShieldTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, SwshActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
