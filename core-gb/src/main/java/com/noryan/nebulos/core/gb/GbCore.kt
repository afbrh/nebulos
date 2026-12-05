package com.noryan.nebulos.core.gb

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Game Boy / Game Boy Color games through gb-recompiled (arcanite24, MIT): the cartridge's code translated ahead of time to C from the player's own ROM and
 * compiled into one library per game, which the Mac builder makes and copies to the device (the APK holds no game code, see [GbLibrary]). A MANY-GAME
 * core: it claims the games in [GAMES] by title; the library holds the ROM it was made from, so the file the launcher passes is not read.
 *
 * Runs in its own `:gb` process. Own data folder per game (`files/gb-<slug>`), saves in `_Nebulos/gb-core/saves/<slug>`.
 */
object GbCore : CoreDescriptor {
    override val id = "gb"
    override val displayName = "gb-recompiled (Game Boy games)"
    override val systems = setOf(System.GB, System.GBC)
    override val version: String get() = "gb-recompiled 9150f87 (nebulos patches)"
    override val extensions = setOf("gb", "gbc")

    /** Raised whenever the engine's calls into the game library change; the Mac builder stamps every library with it (mac-builder/prep_extra.py). */
    const val ENGINE_ID = "1"

    const val EXTRA_ROM_PATH = "nebulos.gb.path"

    /** A supported game: [slug] names its library folder (`gb-<slug>`), [title] is what the player sees. */
    class Game(val slug: String, val title: String, val match: Regex) { val key get() = "gb-$slug" }

    private fun g(slug: String, title: String, re: String) = Game(slug, title, Regex(re, RegexOption.IGNORE_CASE))

    /** Order matters: the first match wins. */
    val GAMES = listOf(
        g("pkred", "Pokemon Red", "^\\s*pok.mon\\W+red\\b"),
        g("pkblue", "Pokemon Blue", "^\\s*pok.mon\\W+blue\\b"),
        g("pkyellow", "Pokemon Yellow", "^\\s*pok.mon\\W+yellow\\b"),
        g("pkgold", "Pokemon Gold", "^\\s*pok.mon\\W+gold\\b"),
        g("pksilver", "Pokemon Silver", "^\\s*pok.mon\\W+silver\\b"),
        g("pkcrystal", "Pokemon Crystal", "^\\s*pok.mon\\W+crystal\\b"),
        g("sml2", "Super Mario Land 2: 6 Golden Coins", "super\\W*mario\\W*land\\W*2"),
        g("sml", "Super Mario Land", "^\\s*super\\W*mario\\W*land\\b"),
        g("mr2", "Metroid II: Return of Samus", "^\\s*metroid\\W*(ii|2)\\b"),
        g("ladx", "Link's Awakening DX", "link.?s\\W*awakening\\W*dx"),
    )

    fun gameFor(title: String?): Game? = title?.let { t -> GAMES.firstOrNull { it.match.containsMatchIn(t) } }
    fun isGbGame(title: String?): Boolean = gameFor(title) != null

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent {
        val game = gameFor(java.io.File(request.romPath).nameWithoutExtension)
        return Intent(ctx, GbActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            putExtra("nebulos.gb.slug", game?.slug.orEmpty())
            putExtra("nebulos.title", game?.title ?: "Game Boy")
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }
    }

    fun register() { CoreRegistry.register(this) }
}
