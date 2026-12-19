package com.noryan.nebulos.core.azahar

import android.content.Context
import com.noryan.nebulos.api.FourByThree

/**
 * "4:3 Fill" for 3DS games on a 4:3 screen (the Retroid Pocket Nova, 1280x960): the top screen is drawn as a native 4:3 picture that
 * fills the window instead of a 5:3 picture stretched taller (see AzaharScreenLayouts.Mode.FILL and the Azahar emulator change
 * `NativeLibrary.setFourThreeFill`, which gives 3D content 25% more vertical field of view and keeps 2D HUD content undistorted).
 * Works for every game without per-game patches, but needs the game to draw its top screen in one 400x240 pass.
 *
 * The choice is stored per game (key = title id for cartridge dumps, otherwise the file name) and defaults to ON on 4:3 screens
 * (same screen test as [FourByThree.defaultOn]) except for titles in [DENY] (known to look wrong with it). It applies live: the
 * menu's Screen Layout row cycles Single Screen / Stacked / Nebulos (4:3 Fill + PiP); Nebulos is this per-game switch.
 */
object AzaharFourThree {
    /** Title ids (16 upper-case hex digits) for which the default is OFF, with why. The user can still turn it on. */
    val DENY: Map<String, String> = emptyMap()

    /**
     * Grezzo's 3D remakes (Ocarina of Time 3D, Majora's Mask 3D; USA/EUR/JPN title ids) draw the extra strips 4:3 Fill reveals, so the
     * emulator's black edge fade (a cover-up for games that cull them) is left off for them.
     */
    private val NO_EDGE_FADE = setOf(
        "0004000000033400", "0004000000033500", "0004000000033600",
        "0004000000125400", "0004000000125500", "0004000000125600",
        // Tri Force Heroes (USA, EUR): the fade shows as black bars top and bottom; try without it.
        "0004000000176F00", "0004000000177000",
    )

    fun fadesEdges(titleId: String?): Boolean = titleId?.uppercase() !in NO_EDGE_FADE

    /** Tri Force Heroes (USA, EUR): its HUD sits low under 4:3 Fill, so HUD elements are pulled to 70% of their distance from the edge. */
    private val HUD_PULL = setOf("0004000000176F00", "0004000000177000")

    /** Every game (user rule 2026-12-18): the small second screen sits in the lower right corner, not the upper right (Tri Force Heroes' own HUD fills the top). */
    @Suppress("UNUSED_PARAMETER")
    fun pipAtBottom(titleId: String?): Boolean = true

    fun hudPull(titleId: String?): Float = if (titleId?.uppercase() in HUD_PULL) 0.7f else 1f

    /** The same games composite a rendered scene with a full-screen quad, so 2D draws use the edge-lock mapping instead of the smooth pin. */
    fun smoothPin2d(titleId: String?): Boolean = fadesEdges(titleId) || hudPull(titleId) != 1f

    private const val PREFS = "nebulos_azahar_state"
    private const val KEY_PREFIX = "fill43_"

    fun gameKey(titleId: String?, romPath: String): String = titleId ?: romPath.substringAfterLast('/')

    fun defaultOn(titleId: String?, widthPx: Int, heightPx: Int): Boolean =
        FourByThree.defaultOn(widthPx, heightPx) && (titleId == null || titleId !in DENY)

    /** Where the per-game choice is kept (SharedPreferences on the device; a map in tests). */
    interface Store {
        fun get(key: String): Boolean?
        fun put(key: String, value: Boolean)
    }

    fun isEnabled(store: Store, gameKey: String, titleId: String?, widthPx: Int, heightPx: Int): Boolean =
        store.get(KEY_PREFIX + gameKey) ?: defaultOn(titleId, widthPx, heightPx)

    fun setEnabled(store: Store, gameKey: String, on: Boolean) = store.put(KEY_PREFIX + gameKey, on)

    private const val PIP_PREFIX = "fill43pip_"

    /**
     * "Nebulos" = 4:3 Fill + PiP (the bottom screen as a 1x window in the upper right corner of the filled top screen), only meaningful while
     * Fill is on. Defaults to ON, on the same screens as Fill, for games that have no saved Fill choice yet (a game whose Fill
     * choice was already saved keeps plain Fill until the user cycles to PiP).
     */
    fun isPipEnabled(store: Store, gameKey: String, titleId: String?, widthPx: Int, heightPx: Int): Boolean =
        store.get(PIP_PREFIX + gameKey) ?: (store.get(KEY_PREFIX + gameKey) == null && defaultOn(titleId, widthPx, heightPx))

    fun setPipEnabled(store: Store, gameKey: String, on: Boolean) = store.put(PIP_PREFIX + gameKey, on)

    /** The mode in force: the per-game 4:3 Fill (with PiP when on) when on, otherwise the global [AzaharScreenLayouts] choice. */
    fun effectiveMode(fillOn: Boolean, global: AzaharScreenLayouts.Mode, pipOn: Boolean = false): AzaharScreenLayouts.Mode =
        if (fillOn) AzaharScreenLayouts.Mode.FILL_PIP else global.normalized()

    /** What the Screen Layout row does when cycled from [current]: the new mode plus the new per-game fill flag and global mode. */
    data class Step(val mode: AzaharScreenLayouts.Mode, val fillOn: Boolean, val global: AzaharScreenLayouts.Mode) {
        val pipOn get() = mode == AzaharScreenLayouts.Mode.FILL_PIP
    }

    fun step(current: AzaharScreenLayouts.Mode, global: AzaharScreenLayouts.Mode, forward: Boolean): Step {
        val m = if (forward) current.next() else current.previous()
        return if (m.perGame) Step(m, true, global) else Step(m, false, m)
    }

    fun prefsStore(ctx: Context): Store = object : Store {
        private val p = ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
        override fun get(key: String) = runCatching { if (p.contains(key)) p.getBoolean(key, false) else null }.getOrNull()
        override fun put(key: String, value: Boolean) { p.edit().putBoolean(key, value).apply() }
    }
}
