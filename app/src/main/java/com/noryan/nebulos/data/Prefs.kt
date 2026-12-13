package com.noryan.nebulos.data

import android.content.Context
import com.noryan.nebulos.api.System

class Prefs(ctx: Context) {
    private val sp = ctx.getSharedPreferences("nebulos", Context.MODE_PRIVATE)
    /** Real path of the ROM folder (All files access is required, so a path is enough). */
    var romDir: String?
        get() = sp.getString("rom_dir", null)
        set(v) { sp.edit().apply { if (v == null) remove("rom_dir") else putString("rom_dir", v) }.apply() }
    /** Real path of the BIOS folder. */
    var biosDir: String?
        get() = sp.getString("bios_dir", null)
        set(v) { sp.edit().apply { if (v == null) remove("bios_dir") else putString("bios_dir", v) }.apply() }
    /** The first-run BIOS search has been answered (found, chosen, or silently none), so it is not repeated at startup. */
    var biosSearched: Boolean
        get() = sp.getBoolean("bios_searched", false)
        set(v) { sp.edit().putBoolean("bios_searched", v).apply() }
    /** Detector revision the stored game systems were computed with (see SystemDetector.VERSION). */
    var detectVersion: Int
        get() = sp.getInt("detect_version", 0)
        set(v) { sp.edit().putInt("detect_version", v).apply() }
    fun systemCore(s: System): String? = sp.getString("syscore_${s.name}", null)
    fun setSystemCore(s: System, id: String?) { sp.edit().apply { if (id == null) remove("syscore_${s.name}") else putString("syscore_${s.name}", id) }.apply() }
    /** How the game list is drawn: "list" (names) or "art" (a grid of square covers); Art unless the user chose List (an older choice of a cover view reads as Art). */
    var viewMode: String
        get() = if (sp.getString("view_mode", "art") == "list") "list" else "art"
        set(v) { sp.edit().putString("view_mode", v).apply() }
    /** The two view switches: TIMELINE VIEW (the Zelda / Metroid timeline instead of the grid or list) and ART (cover art instead of plain names). */
    var timelineView: Boolean
        get() = sp.getBoolean("timeline_view", true)
        set(v) { sp.edit().putBoolean("timeline_view", v).apply() }
    var showArt: Boolean
        get() = sp.getBoolean("show_art", true)
        set(v) { sp.edit().putBoolean("show_art", v).apply() }
    /** Selected content tab: 0 = GAMES, else a collection id. Resolved against the live collections on use (never trusted blindly). */
    var selectedTab: Long
        get() = sp.getLong("selected_tab", 0L)
        set(v) { sp.edit().putLong("selected_tab", v).apply() }
}
