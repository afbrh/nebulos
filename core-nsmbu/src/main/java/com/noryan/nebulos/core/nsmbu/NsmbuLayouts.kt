package com.noryan.nebulos.core.nsmbu

import java.io.ByteArrayOutputStream
import java.io.File
import java.io.RandomAccessFile
import java.nio.ByteBuffer
import java.nio.ByteOrder

/**
 * The 4:3 view's layouts, as a data override of `Pack/Layout.pack` made from the player's own game files (the port's trial32/layout43.py, on the device:
 * the two make the same bytes). The port's view puts every 1280x720 canvas in the middle of a 1280x960 screen; here:
 *  - full-screen panes (fades, backgrounds, frames, the pictures of screen captures) grow to cover all of it,
 *  - the level's and the map's displays, the title's copyright line and the menus' return buttons move out to the top and bottom edges
 *    (their resting places and every key of the animations that move them up or down),
 *  - the menus' background (SelectBG) is scaled up whole.
 */
object NsmbuLayouts {
    private const val VERSION = "1"
    private const val GROW = 4.0 / 3.0
    private const val EDGE = 120.0   // (960 - 720) / 2

    private val UP = mapOf(
        "GameScene" to listOf("N_Scroll_00", "N_ZankiAll_00", "N_Coin_00", "N_TimerScore_00", "N_VSPlayer_00", "N_FreeZanki_00", "N_Light_00", "Pa_ModelPlayIndex_00"),
        "CourseSelectScene" to listOf("N_WorldCourse_00", "N_CourseName_00", "N_StarCoinNum_00", "N_MiddleFlag_00", "N_Zanki_00", "N_Menu_00", "N_Zoom_00"),
    )
    private val DOWN = mapOf(
        "GameScene" to listOf("Pa_Cancel_00"),
        "CourseSelectScene" to listOf("N_Camera_00", "N_Item_00", "N_Return_00"),
        "SaveDataSelect" to listOf("N_Return_00"),
        "PlayerNumSelect" to listOf("Pa_ReturnBtn_00"),
        "CharacterSelect" to listOf("Pa_Return_00"),
        "TitleMarioPlusLuigi" to listOf("T_Nintendo_00", "T_Ver_00"),
    )
    /** Panes under these names inside a layout are not the same pane as the one meant (a name used twice). */
    private val ONLY_DEPTH = mapOf("CourseSelectScene/N_StarCoinNum_00" to 2, "CourseSelectScene/N_Zanki_00" to 2)
    private val SCALE = mapOf("SelectBG" to listOf("N_Sky_00", "N_Sky_01"))
    /** Pictures of blurred screen captures (the area captured, N_Capture_00, stays the canvas's). */
    private val CAPTURES = setOf("PauseGame", "CmnWindow", "ChallengeSelectWindow", "RecordList")
    private val PANES = setOf("pan1", "txt1", "pic1", "wnd1", "bnd1", "prt1", "ali1", "scr1", "cpt1")

    /** Makes `<mods>/romfs/Pack/Layout.pack` unless it is there already for this version and game file. */
    fun ensure(romfs: File, mods: File, onWork: () -> Unit) {
        val out = File(mods, "romfs/Pack/Layout.pack")
        val stamp = File(mods, "version")
        val want = "$VERSION ${romfs.length()}"
        if (out.isFile && stamp.isFile && stamp.readText() == want) return
        onWork()
        stamp.delete()
        val pack = build(readRomFile(romfs, "Pack/Layout.pack"))
        out.parentFile?.mkdirs()
        out.writeBytes(pack)
        stamp.writeText(want)
    }

    // ---- the game's RomFS image
    private fun readRomFile(romfs: File, path: String): ByteArray = RandomAccessFile(romfs, "r").use { f ->
        fun read(at: Long, n: Int) = ByteArray(n).also { f.seek(at); f.readFully(it) }
        val h = le(read(0, 80))
        fun field(i: Int) = h.getLong(i * 8)
        val dm = le(read(field(3), field(4).toInt()))
        val fm = le(read(field(7), field(8).toInt()))
        val data = field(9)
        fun name(table: ByteBuffer, at: Int, n: Int) = String(table.array(), at, n, Charsets.UTF_8)
        val parts = path.split('/')
        var dir = 0
        for (part in parts.dropLast(1)) {
            var child = dm.getInt(dir + 8)
            while (child != -1 && name(dm, child + 24, dm.getInt(child + 20)) != part) child = dm.getInt(child + 4)
            require(child != -1) { "no $path in the game data" }
            dir = child
        }
        var file = dm.getInt(dir + 12)
        while (file != -1 && name(fm, file + 32, fm.getInt(file + 28)) != parts.last()) file = fm.getInt(file + 4)
        require(file != -1) { "no $path in the game data" }
        read(data + fm.getLong(file + 8), fm.getLong(file + 16).toInt())
    }

    private fun le(b: ByteArray): ByteBuffer = ByteBuffer.wrap(b).order(ByteOrder.LITTLE_ENDIAN)

    // ---- archives
    private class Entry(val name: String, val at: Int, val size: Int, val index: Int)

    /** The files of the SARC at d[base]: absolute offsets and sizes. */
    private fun sarc(d: ByteBuffer, base: Int): List<Entry> {
        val hl = d.getShort(base + 4).toInt() and 0xFFFF
        val data = d.getInt(base + 0xC)
        val cnt = d.getShort(base + hl + 6).toInt() and 0xFFFF
        val p = base + hl + 0xC
        val names = p + cnt * 16 + 8
        return (0 until cnt).map { i ->
            val attr = d.getInt(p + 16 * i + 4)
            val beg = d.getInt(p + 16 * i + 8)
            val end = d.getInt(p + 16 * i + 12)
            Entry(cstring(d, names + (attr and 0xFFFF) * 4, 256), base + data + beg, end - beg, i)
        }
    }

    private fun cstring(d: ByteBuffer, at: Int, max: Int): String {
        var n = 0
        while (n < max && at + n < d.capacity() && d.get(at + n) != 0.toByte()) n++
        return String(d.array(), at, n, Charsets.UTF_8)
    }

    private fun tag(d: ByteBuffer, at: Int) = String(d.array(), at, 4, Charsets.ISO_8859_1)
    private fun u16(d: ByteBuffer, at: Int) = d.getShort(at).toInt() and 0xFFFF
    private fun u8(d: ByteBuffer, at: Int) = d.get(at).toInt() and 0xFF
    private fun add(d: ByteBuffer, at: Int, v: Double) { d.putFloat(at, (d.getFloat(at).toDouble() + v).toFloat()) }

    // ---- layouts and animations
    private fun patchLayout(layout: String, d: ByteBuffer, base: Int, grown: HashMap<String, DoubleArray>): Int {
        var off = base + u16(d, base + 6)
        val num = u16(d, base + 16)
        var depth = 0
        var done = 0
        repeat(num) {
            val t = tag(d, off)
            val size = d.getInt(off + 4)
            if (t in PANES) {
                val name = cstring(d, off + 12, 24)
                val sx = d.getFloat(off + 68); val sy = d.getFloat(off + 72); val w = d.getFloat(off + 76); val h = d.getFloat(off + 80)
                if (depth == (ONLY_DEPTH["$layout/$name"] ?: depth)) {
                    if (UP[layout]?.contains(name) == true) { add(d, off + 48, EDGE); done++ }
                    if (DOWN[layout]?.contains(name) == true) { add(d, off + 48, -EDGE); done++ }
                }
                if (SCALE[layout]?.contains(name) == true) {
                    d.putFloat(off + 68, (sx * GROW).toFloat()); d.putFloat(off + 72, (sy * GROW).toFloat()); done++
                } else if (layout in CAPTURES && name == "P_Capture_00") {
                    d.putFloat(off + 80, (h * GROW).toFloat()); done++   // the picture of the capture covers the screen
                } else if (layout !in SCALE && (t == "pic1" || t == "wnd1") && "Capture" !in name && w >= 1270 && h >= 640 && h <= 760 &&
                    Math.abs(sx - 1.0) < 0.01 && Math.abs(sy - 1.0) < 0.01) {
                    // a window frame is stretched to the screen; a picture grows whole (its sides cut)
                    val tall = t == "wnd1"
                    d.putFloat(off + 76, if (tall) w else (w * GROW).toFloat()); d.putFloat(off + 80, (h * GROW).toFloat())
                    grown[name] = doubleArrayOf(if (tall) 1.0 else GROW, GROW)   // (and the sizes its animations give it)
                    done++
                }
            } else if (t == "pas1") depth++ else if (t == "pae1") depth--
            off += size
        }
        return done
    }

    private fun patchAnimation(layout: String, d: ByteBuffer, base: Int, grown: HashMap<String, DoubleArray>): Int {
        var off = base + u16(d, base + 6)
        var done = 0
        repeat(u16(d, base + 16)) {
            val size = d.getInt(off + 4)
            if (tag(d, off) == "pai1") {
                val cnt = u16(d, off + 14)
                val tbl = off + d.getInt(off + 16)
                for (i in 0 until cnt) {
                    val c = off + d.getInt(tbl + 4 * i)
                    val pane = cstring(d, c, 28)
                    val sign = if (UP[layout]?.contains(pane) == true) 1 else if (DOWN[layout]?.contains(pane) == true) -1 else 0
                    val grow = grown[pane]
                    if (sign == 0 && grow == null) continue
                    for (k in 0 until u8(d, c + 28)) {
                        val tg = c + d.getInt(c + 32 + 4 * k)
                        if (tag(d, tg) != "FLPA") continue
                        for (e in 0 until u8(d, tg + 4)) {
                            val en = tg + d.getInt(tg + 8 + 4 * e)
                            val target = u8(d, en + 1)
                            val curve = u8(d, en + 2)
                            val keys = u16(d, en + 4)
                            val ko = d.getInt(en + 8)
                            val moves = target == 1 && sign != 0                       // translate y
                            val sizes = (target == 8 || target == 9) && grow != null    // width, height
                            if (!moves && !sizes) continue
                            for (j in 0 until keys) {
                                val at = en + ko + (if (curve == 2) 12 else 8) * j + 4
                                if (moves) add(d, at, sign * EDGE) else d.putFloat(at, (d.getFloat(at) * grow!![target - 8]).toFloat())
                            }
                            done++
                        }
                    }
                }
            }
            off += size
        }
        return done
    }

    // ---- Yaz0
    private fun unyaz0(d: ByteArray): ByteArray {
        val n = ByteBuffer.wrap(d).getInt(4)
        val out = ByteArray(n)
        var o = 0; var i = 16; var code = 0; var bits = 0
        while (o < n) {
            if (bits == 0) { code = d[i++].toInt() and 0xFF; bits = 8 }
            if (code and 0x80 != 0) out[o++] = d[i++]
            else {
                val a = d[i].toInt() and 0xFF; val b = d[i + 1].toInt() and 0xFF; i += 2
                val dist = ((a and 15) shl 8 or b) + 1
                val len = if (a shr 4 != 0) (a shr 4) + 2 else (d[i++].toInt() and 0xFF) + 18
                repeat(len) { out[o] = out[o - dist]; o++ }
            }
            code = (code shl 1) and 0xFF; bits--
        }
        return out
    }

    private fun yaz0(data: ByteArray, align: Int): ByteArray {
        val n = data.size
        val out = ByteArray(16 + n + n / 8 + 16)
        "Yaz0".toByteArray().copyInto(out)
        ByteBuffer.wrap(out).putInt(4, n).putInt(8, align)
        var o = 16; var i = 0
        val heads = HashMap<Int, Int>(1 shl 16)
        val prev = IntArray(4096)
        fun key(k: Int) = (data[k].toInt() and 0xFF) shl 16 or ((data[k + 1].toInt() and 0xFF) shl 8) or (data[k + 2].toInt() and 0xFF)
        fun insert(k: Int) {
            if (k + 3 <= n) { val h = key(k); prev[k and 4095] = heads[h] ?: -1; heads[h] = k }
        }
        while (i < n) {
            val codeAt = o++
            var code = 0
            for (bit in 0 until 8) {
                if (i >= n) break
                var best = 0; var dist = 0
                var j = if (i + 3 <= n) heads[key(i)] ?: -1 else -1
                val limit = minOf(273, n - i)
                var tries = 48
                while (j >= 0 && i - j <= 4096 && tries > 0) {
                    if (best < limit && data[j + best] == data[i + best]) {
                        var len = 0
                        while (len < limit && data[j + len] == data[i + len]) len++
                        if (len > best) { best = len; dist = i - j; if (len == limit) break }
                    }
                    val next = prev[j and 4095]
                    if (next >= j) break
                    j = next; tries--
                }
                if (best >= 3) {
                    val d = dist - 1
                    if (best >= 18) { out[o++] = (d shr 8).toByte(); out[o++] = d.toByte(); out[o++] = (best - 18).toByte() }
                    else { out[o++] = ((best - 2) shl 4 or (d shr 8)).toByte(); out[o++] = d.toByte() }
                    for (k in i until i + best) insert(k)
                    i += best
                } else {
                    code = code or (0x80 shr bit)
                    out[o++] = data[i]
                    insert(i)
                    i++
                }
            }
            out[codeAt] = code.toByte()
        }
        return out.copyOf(o)
    }

    // ---- the pack
    private fun build(pack: ByteArray): ByteArray {
        val p = le(pack)
        val entries = sarc(p, 0)
        val changed = HashMap<Int, ByteArray>()
        val seen = HashSet<String>()
        for (e in entries) {
            if (!e.name.startsWith("Layout/") || !e.name.endsWith(".szs")) continue
            val layout = e.name.split('/')[1].substringBefore('.')
            val raw = unyaz0(pack.copyOfRange(e.at, e.at + e.size))
            val d = le(raw)
            val parts = sarc(d, 0).flatMap { if (it.name.endsWith(".arc")) sarc(d, it.at) else listOf(it) }
            val grown = HashMap<String, DoubleArray>()
            var done = 0
            for (part in parts) if (part.name == "blyt/$layout.bflyt") done += patchLayout(layout, d, part.at, grown)
            for (part in parts) if (part.name.endsWith(".bflan")) done += patchAnimation(layout, d, part.at, grown)
            if (done > 0) {
                changed[e.index] = yaz0(raw, ByteBuffer.wrap(pack).getInt(e.at + 8))
                seen += layout
            }
        }
        require((UP.keys + DOWN.keys + SCALE.keys).all { it in seen }) { "the game's layouts are not the expected ones" }

        val hl = u16(p, 4)
        val data = p.getInt(0xC)
        val table = hl + 0xC
        val out = ByteArrayOutputStream(pack.size + 1_000_000)
        out.write(pack, 0, data)
        val spans = IntArray(entries.size * 2)
        for (e in entries.sortedBy { it.at }) {
            val align = minOf(e.at and -e.at, 0x2000)
            while (out.size() % align != 0) out.write(0)
            val blob = changed[e.index]
            spans[e.index * 2] = out.size() - data
            if (blob != null) out.write(blob) else out.write(pack, e.at, e.size)
            spans[e.index * 2 + 1] = out.size() - data
        }
        val result = out.toByteArray()
        val r = le(result)
        for (i in entries.indices) { r.putInt(table + 16 * i + 8, spans[i * 2]); r.putInt(table + 16 * i + 12, spans[i * 2 + 1]) }
        r.putInt(8, result.size)
        return result
    }
}
