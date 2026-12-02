package com.noryan.nebulos.core.otherm

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Metroid: Other M (Wii, USA R3OE01 revision 1) via gminustwo/otherm-recomp (GPLv3, built on WiiCompiled and Aurora): the game's PowerPC code statically recompiled to
 * native arm64, with the Wii's graphics, sound and controllers replaced. NOT an emulator. A ONE-GAME core: the title matcher in CoreSetup claims the game; Dolphin
 * stays selectable per game in the core picker.
 *
 * Own everything: its own process (`:otherm`), its own data folder (`<external files>/otherm`: settings, memory, logs, controller profile), its own game files
 * (`<disc image's volume>/Nebulos-gamedata/R3OE01/DATA`, about 7 GB, unpacked from the user's own image on the first launch) and its own saves and save states
 * (`<_Nebulos>/otherm-core`).
 */
object OthermCore : CoreDescriptor {
    override val id = "otherm"
    override val displayName = "Other M native port"
    // GameCube too: the scan files an .rvz it cannot tell apart as GameCube (the title matcher keeps this core to its one game either way).
    override val systems = setOf(System.WII, System.GAMECUBE)
    override val version: String get() = "otherm-recomp 7f0bbd2 (nebulos)"
    override val extensions = setOf("rvz", "iso", "wbfs", "ciso", "gcz", "wia")

    const val EXTRA_ROM_PATH = "nebulos.otherm.path"
    const val GAME_ID = "R3OE01"
    const val GAME_TITLE = "Metroid: Other M"

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        // Until the device has built the game from the disc, the setup screen comes first.
        Intent(ctx, if (OthermBuild.ready(ctx)) OthermActivity::class.java else OthermSetupActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.title", GAME_TITLE)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
