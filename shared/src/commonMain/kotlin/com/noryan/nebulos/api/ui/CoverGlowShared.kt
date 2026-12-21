package com.noryan.nebulos.api.ui

import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.zIndex

/**
 * The one way Nebulos shows what is selected: a steady glow in the colours round the edge of the last selected game's cover,
 * white until a game has been selected. The colours are also written to a file, so a game's own process has them for its menu.
 */
object CoverGlow {
    const val STRENGTH = 0.85f

    /** Stops round a rectangle, clockwise from the right-hand edge, the last equal to the first; null = white. */
    var colors by mutableStateOf<List<Color>?>(null)
        private set

    /** Sets the colours in memory only; the Android side also writes them to a file (see api module: CoverGlow.set / load). */
    fun update(c: List<Color>?) { colors = c }
}

/** Rings round the rectangle at [topLeft], each wider and fainter, [reach] px out. */
fun DrawScope.glowRings(
    reach: Float, radius: Float, strength: Float = CoverGlow.STRENGTH,
    topLeft: Offset = Offset.Zero, box: Size = size,
) {
    val edge = CoverGlow.colors
    val brush = if (edge == null) SolidColor(Color.White) else Brush.sweepGradient(
        *edge.mapIndexed { n, c -> n / (edge.size - 1f) to c }.toTypedArray(),
        center = Offset(topLeft.x + box.width / 2f, topLeft.y + box.height / 2f),
    )
    val step = 0.62.dp.toPx()
    val steps = (reach / step).toInt().coerceAtLeast(1)
    for (k in 1..steps) {
        val t = k / steps.toFloat()
        val grow = step * k
        drawRoundRect(brush, topLeft = Offset(topLeft.x - grow, topLeft.y - grow), size = Size(box.width + grow * 2, box.height + grow * 2),
            cornerRadius = CornerRadius(radius + grow), alpha = strength * 0.6f * (1f - t) * (1f - t), style = Stroke(width = 1.6.dp.toPx()))
    }
}

/**
 * Marks the selected item. Put it before any clip or background. [inset] draws the rectangle inside the item's bounds, for rows
 * that reach the screen edge.
 */
fun Modifier.coverGlow(on: Boolean, radius: Dp = 8.dp, inset: Dp = 0.dp, reach: Dp = 10.dp): Modifier =
    zIndex(if (on) 1f else 0f).drawBehind {
        if (on) {
            val i = inset.toPx()
            glowRings(reach.toPx(), radius.toPx(), topLeft = Offset(i, i), box = Size(size.width - 2 * i, size.height - 2 * i))
        }
    }

