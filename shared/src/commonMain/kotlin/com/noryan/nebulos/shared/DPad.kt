package com.noryan.nebulos.shared

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.size
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.unit.Dp
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown

private val PadBody = Color(0xFF444444)
private val PadHeld = Color(0xFF7A7A7A)
private val PadArrow = Color(0xFFE6E6EA)

/**
 * A Game Boy style cross, one piece (not four buttons): the finger can slide across it from one direction to the next without lifting, and the space between two
 * arms presses both, so diagonals work. The pointer's place against the centre picks the directions: one axis counts when it is past the dead zone and not far smaller
 * than the other, so straight on an arm gives one direction and a corner gives two. The pressed arms light up. A tap of haptic feedback when the set of directions changes.
 */
@Composable
fun DPad(size: Dp, held: IntArray, modifier: Modifier = Modifier) {
    val haptic = LocalPadHaptic.current
    var lit by remember { mutableIntStateOf(0) }       // the directions shown pressed (GbKey bits)
    fun set(bits: Int) {
        val all = GbKey.UP or GbKey.DOWN or GbKey.LEFT or GbKey.RIGHT
        if (bits != lit) { held[0] = (held[0] and all.inv()) or bits; lit = bits; haptic() }
    }
    Canvas(modifier.size(size).pointerInput(Unit) {
        awaitEachGesture {
            val c = Offset(this.size.width / 2f, this.size.height / 2f)
            val half = this.size.width / 2f
            fun dirs(p: Offset): Int {
                val dx = (p.x - c.x) / half; val dy = (p.y - c.y) / half
                val ax = kotlin.math.abs(dx); val ay = kotlin.math.abs(dy)
                val dead = 0.16f
                var bits = 0
                if (ax >= dead && ax >= 0.4f * ay) bits = bits or (if (dx > 0) GbKey.RIGHT else GbKey.LEFT)
                if (ay >= dead && ay >= 0.4f * ax) bits = bits or (if (dy > 0) GbKey.DOWN else GbKey.UP)
                return bits
            }
            val down = awaitFirstDown(requireUnconsumed = false); down.consume()
            set(dirs(down.position))
            while (true) {
                val ev = awaitPointerEvent(); val ch = ev.changes.firstOrNull() ?: break
                if (!ch.pressed) break
                ch.consume(); set(dirs(ch.position))
            }
            set(0)
        }
    }) {
        val s = this.size.width; val t = s / 3f; val r = CornerRadius(s * 0.07f)
        // the cross: one vertical and one horizontal arm, the same grey (so the middle does not show a seam)
        drawRoundRect(PadBody, Offset(t, 0f), Size(t, s), r)
        drawRoundRect(PadBody, Offset(0f, t), Size(s, t), r)
        // an arm lights where it is held: the half of the arm from the middle out
        if (lit and GbKey.UP != 0) drawRoundRect(PadHeld, Offset(t, 0f), Size(t, t * 1.5f), r)
        if (lit and GbKey.DOWN != 0) drawRoundRect(PadHeld, Offset(t, s - t * 1.5f), Size(t, t * 1.5f), r)
        if (lit and GbKey.LEFT != 0) drawRoundRect(PadHeld, Offset(0f, t), Size(t * 1.5f, t), r)
        if (lit and GbKey.RIGHT != 0) drawRoundRect(PadHeld, Offset(s - t * 1.5f, t), Size(t * 1.5f, t), r)
        // the arrows at the arm ends, and the dimple in the middle
        fun arrow(cx: Float, cy: Float, dx: Float, dy: Float) {
            val a = t * 0.16f
            val p = Path().apply {
                moveTo(cx + dx * a * 1.2f, cy + dy * a * 1.2f)
                lineTo(cx - dx * a * 0.6f + dy * a * 1.3f, cy - dy * a * 0.6f + dx * a * 1.3f)
                lineTo(cx - dx * a * 0.6f - dy * a * 1.3f, cy - dy * a * 0.6f - dx * a * 1.3f)
                close()
            }
            drawPath(p, PadArrow)
        }
        arrow(s / 2f, t * 0.42f, 0f, -1f); arrow(s / 2f, s - t * 0.42f, 0f, 1f)
        arrow(t * 0.42f, s / 2f, -1f, 0f); arrow(s - t * 0.42f, s / 2f, 1f, 0f)
        drawCircle(Color(0xFF353535), t * 0.22f, Offset(s / 2f, s / 2f))
    }
}
