package com.noryan.nebulos.core.azahar

import android.os.Handler
import android.os.Looper
import org.citra.citra_emu.NativeLibrary

/**
 * The Legend of Zelda: Tri Force Heroes. In single player the game switches between Link and the two Doppels when one
 * of three panels on the touch screen is tapped. One button (R3) taps the three panels in turn, so switching needs no touch.
 *
 * Idea and panel positions from Triforce-Recompiled (Tillundmausi, GPL-2.0-or-later): touch-screen pixels (320x240)
 * x = 236, y = 36 / 115 / 196. We only use the idea and the numbers; the code is our own, on top of the Azahar core.
 */
object TriforceDoppel {
    private val TITLE_IDS = setOf("0004000000176F00" /* USA */, "0004000000177000" /* EUR */)
    private val PANELS = arrayOf(236 to 36, 236 to 115, 236 to 196)
    private const val TAP_MS = 90L

    private var next = 0
    private val main = Handler(Looper.getMainLooper())

    fun applies(titleId: String?) = titleId in TITLE_IDS

    /**
     * Taps the next panel. [bottom] is the window rectangle the bottom screen is drawn in; the touch goes in as a window
     * pixel, which Azahar maps back to the touch screen. Returns false if nothing was tapped.
     */
    fun cycle(bottom: AzaharScreenLayouts.Rect?): Boolean {
        if (bottom == null) return false
        val (px, py) = PANELS[next]
        next = (next + 1) % PANELS.size
        val x = bottom.x + (px + 0.5f) * bottom.width / 320f
        val y = bottom.y + (py + 0.5f) * bottom.height / 240f
        NativeLibrary.onTouchEvent(x, y, true)
        main.postDelayed({ NativeLibrary.onTouchEvent(x, y, false) }, TAP_MS)
        return true
    }
}
