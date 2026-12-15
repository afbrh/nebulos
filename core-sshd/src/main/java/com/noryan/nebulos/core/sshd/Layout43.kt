package com.noryan.nebulos.core.sshd

import java.io.File
import java.nio.ByteBuffer

/**
 * Skyward Sword HD on a 4:3 screen: the runtime lays the game out on an 812x609 canvas, but the game's 2D layouts are made for 812x456, so their
 * edge items would sit inside the picture. This edits copies of the player's own layout files (U8 archives of brlyt / brlan, as on the Wii):
 * only vertical positions and a few heights change, so every file keeps its size. The runtime serves the copies in place of the originals
 * (`LARECOMP_MODS`). No game data is in the app; the originals are never written.
 */
object Layout43 {
    private const val VERSION = 1
    private const val W = 90.4   // 76.5 screen units in a 960x540 layout
    private const val T = 76.5   // the same in a 456-high layout
    private const val TALL = 0.0 // a full-screen picture: its height 456 -> 609

    private fun move(dy: Double, vararg panes: String) = panes.associateWith { dy }

    private val TABLE: Map<String, Map<String, Map<String, Double>>> = mapOf(
        "DoButton.arc" to mapOf(
            "basicPosition_00" to move(W, "N_heartAll_00", "N_shieldAll_00", "N_forceAll_00", "N_help_00") +
                move(-W, "N_rupyAll_00", "N_remoAll_00", "N_nunAll_00", "N_save_00", "N_recenter_00"),
            // the menu frame's bars, title and name plate go out with their edge; N_next_01 is parked below the widescreen picture
            "commonTitle_00" to move(W, "P_bgS_06", "P_bg_01", "P_bg_05", "P_bg_09", "P_bg_10", "P_bg_11", "P_uefuchi_00", "P_loop_00",
                "P_bgGara_02", "P_bgGara_03", "P_bgGara_00", "N_nameSpace_00", "N_tittle_00") +
                move(-W, "P_bg_08", "P_bg_03", "P_loop_01", "P_bg_02", "P_bgGara_01", "N_next_01"),
        ),
        "MenuPause.arc" to mapOf(
            "pauseBace_00" to move(TALL, "P_capture_00", "P_capture_01", "P_capture_02", "N_canvas_01"),
            "pauseInfo_00" to move(-T, "N_back_00", "N_reset_00", "N_resetOpts_00") + move(T, "N_next_00"),
            "pause_00" to move(-W, "N_options_00"),
        ),
        "Map2D.arc" to mapOf(
            "map_00" to move(TALL, "P_capture_00", "P_map_03", "P_map_04", "P_shadow_02", "P_shadow_03") +
                move(T, "P_map_01", "P_shadow_01", "N_title_00") +
                move(-T, "P_map_05", "P_shadow_00", "N_backZoom_00", "N_nameRotate_00"),
        ),
        "MenuOptions.arc" to mapOf("optionsInfo_00" to move(-W, "N_back_00", "N_back_01")),
        "MenuHelp.arc" to mapOf("controlGuide_00" to move(-W, "N_close_00", "N_back_00")),
        "Title2D.arc" to mapOf("titleBG_00" to move(-T, "N_text_00", "P_nintendo_00")),
        "FileSelect.arc" to mapOf("fileSelect_00" to move(-T, "N_titleOptn_00", "N_titleBack_00", "N_cmnBtns_00")),
    )

    /** Writes the edited copies under [out]`/romfs/Layout` (again only when the game's files or these edits change). False: not all could be made. */
    fun build(romfs: File, out: File): Boolean {
        val dir = File(out, "romfs/Layout")
        val stamp = File(out, "stamp")
        val want = "$VERSION " + TABLE.keys.joinToString(" ") { File(romfs, "Layout/$it").let { f -> "$it:${f.length()}:${f.lastModified()}" } }
        if (stamp.isFile && stamp.readText() == want && TABLE.keys.all { File(dir, it).isFile }) return true
        out.deleteRecursively()
        dir.mkdirs()
        TABLE.forEach { (arc, layouts) ->
            val bytes = File(romfs, "Layout/$arc").readBytes()
            edit(bytes, layouts)
            File(dir, arc).writeBytes(bytes)
        }
        stamp.writeText(want)
        return true
    }

    private class Entry(val name: String, val offset: Int)

    private fun edit(bytes: ByteArray, layouts: Map<String, Map<String, Double>>) {
        val b = ByteBuffer.wrap(bytes)
        val files = ArrayList<Entry>().also { list(b, 0, it) }
        layouts.forEach { (layout, panes) ->
            val found = HashSet<String>()
            files.forEach { f ->
                if (f.name == "$layout.brlyt") panes(b, f.offset, panes, found)
                else if (f.name.startsWith("${layout}_") && f.name.endsWith(".brlan")) keys(b, f.offset, panes)
            }
            require(found == panes.keys) { "$layout: missing ${panes.keys - found}" }
        }
    }

    private fun name(b: ByteBuffer, at: Int, max: Int): String {
        var end = at
        while (end < at + max && end < b.limit() && b.get(end) != 0.toByte()) end++
        return String(b.array(), at, end - at, Charsets.ISO_8859_1)
    }

    private fun tag(b: ByteBuffer, at: Int) = String(b.array(), at, 4, Charsets.ISO_8859_1)

    /** The files of the U8 archive at [base] (archives inside it opened too). */
    private fun list(b: ByteBuffer, base: Int, out: MutableList<Entry>) {
        val root = base + b.getInt(base + 4)
        val count = b.getInt(root + 8)
        val strings = root + count * 12
        for (i in 1 until count) {
            val typeName = b.getInt(root + i * 12)
            if (typeName ushr 24 != 0) continue  // a folder
            val at = base + b.getInt(root + i * 12 + 4)
            if (b.getInt(at) == 0x55AA382D) list(b, at, out)
            else out.add(Entry(name(b, strings + (typeName and 0xFFFFFF), 128), at))
        }
    }

    private fun addY(b: ByteBuffer, at: Int, dy: Double) {
        b.putFloat(at, (b.getFloat(at).toDouble() + dy).toFloat())
    }

    private fun panes(b: ByteBuffer, start: Int, want: Map<String, Double>, found: MutableSet<String>) {
        var o = start + (b.getShort(start + 12).toInt() and 0xFFFF)
        repeat(b.getShort(start + 14).toInt() and 0xFFFF) {
            if (tag(b, o) in PANE_TAGS) {
                val n = name(b, o + 12, 16)
                val dy = want[n]
                if (dy != null) {
                    found.add(n)
                    if (dy == TALL) b.putFloat(o + 72, (b.getFloat(o + 72).toDouble() * 609 / 456).toFloat()) else addY(b, o + 40, dy)
                }
            }
            o += b.getInt(o + 4)
        }
    }

    /** The animations' own vertical positions of the moved panes (they would put a pane back). */
    private fun keys(b: ByteBuffer, start: Int, want: Map<String, Double>) {
        var o = start + (b.getShort(start + 12).toInt() and 0xFFFF)
        repeat(b.getShort(start + 14).toInt() and 0xFFFF) {
            if (tag(b, o) == "pai1") {
                val table = o + b.getInt(o + 16)
                for (i in 0 until (b.getShort(o + 14).toInt() and 0xFFFF)) {
                    val content = o + b.getInt(table + i * 4)
                    val dy = want[name(b, content, 20)]
                    if (dy == null || dy == TALL) continue
                    for (k in 0 until (b.get(content + 20).toInt() and 0xFF)) {
                        val info = content + b.getInt(content + 24 + k * 4)
                        if (tag(b, info) != "RLPA") continue
                        for (t in 0 until (b.get(info + 4).toInt() and 0xFF)) {
                            val target = info + b.getInt(info + 8 + t * 4)
                            if (b.get(target + 1).toInt() != 1 || b.get(target + 2).toInt() != 2) continue  // translate Y, smooth keys
                            val first = target + b.getInt(target + 8)
                            for (j in 0 until (b.getShort(target + 4).toInt() and 0xFFFF)) addY(b, first + j * 12 + 4, dy)
                        }
                    }
                }
            }
            o += b.getInt(o + 4)
        }
    }

    private val PANE_TAGS = setOf("pan1", "pic1", "txt1", "bnd1", "wnd1")
}
