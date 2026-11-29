package com.noryan.nebulos.core.oracles

import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * The Legend of Zelda: Oracle of Ages and Oracle of Seasons (Game Boy Color) via oracles-decomp (GPL-3.0): both games rewritten natively in C. The
 * graphics, sound and data come from the user's own ROM; nothing of them is bundled. A TWO-GAME core: it claims the games by title; the ROM's SHA-1
 * is checked when a game starts.
 *
 * Runs in its own `:oracles` process. Own data folder (`files/oracles`, one folder per game), saves in `_Nebulos/oracles-core`.
 */
object OraclesCore : CoreDescriptor {
    override val id = "oracles"
    override val displayName = "Oracles (Ages and Seasons)"
    override val systems = setOf(System.GBC, System.GB)
    override val version: String get() = "oracles-decomp 1.0.13 (nebulos patches)"
    override val extensions = setOf("gbc", "gb")

    const val EXTRA_ROM_PATH = "nebulos.oracles.path"

    private val TITLE = Regex("oracle\\W+of\\W+(ages|seasons)", RegexOption.IGNORE_CASE)
    fun isOracleTitle(title: String): Boolean = TITLE.containsMatchIn(title)

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent(ctx, OraclesActivity::class.java).apply {
            putExtra(EXTRA_ROM_PATH, request.romPath)
            val seasons = request.romPath.contains("season", ignoreCase = true)
            putExtra("nebulos.title", if (seasons) "Oracle of Seasons" else "Oracle of Ages")
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
