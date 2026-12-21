package com.noryan.nebulos.api.ui

import android.content.Context
import android.graphics.Canvas
import android.graphics.ColorFilter
import android.graphics.Paint
import android.graphics.PixelFormat
import android.graphics.RectF
import android.graphics.SweepGradient
import android.graphics.drawable.Drawable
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
import androidx.compose.ui.graphics.toArgb
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.zIndex
import java.io.File


private const val GLOW_FILE = "cover_glow"

/** Sets the colours and writes them to a file, so a game's own process has them for its menu. */
fun CoverGlow.set(ctx: Context, c: List<Color>?) {
    update(c)
    runCatching { File(ctx.filesDir, GLOW_FILE).writeText(c.orEmpty().joinToString(",") { it.toArgb().toString() }) }
}

fun CoverGlow.load(ctx: Context) {
    update(runCatching { File(ctx.filesDir, GLOW_FILE).readText().split(",").map { Color(it.toInt()) } }.getOrNull()?.takeIf { it.size > 1 })
}

/** The same glow for a plain View (the loading screen's error panel); drawn inside the view's bounds. */
class CoverGlowDrawable(private val density: Float, private val on: Boolean) : Drawable() {
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.STROKE }

    override fun draw(canvas: Canvas) {
        if (!on) return
        val b = bounds
        val edge = CoverGlow.colors
        paint.shader = edge?.let { e -> SweepGradient(b.exactCenterX(), b.exactCenterY(), IntArray(e.size) { e[it].toArgb() }, null) }
        paint.color = android.graphics.Color.WHITE
        paint.strokeWidth = 1.6f * density
        val steps = 10
        val step = 0.62f * density
        for (k in 1..steps) {
            val t = k / steps.toFloat()
            val inset = step * (steps - k) + paint.strokeWidth
            paint.alpha = (255 * CoverGlow.STRENGTH * (0.1f + 0.6f * (1f - t) * (1f - t))).toInt()
            val radius = 8f * density + step * k
            canvas.drawRoundRect(RectF(b.left + inset, b.top + inset, b.right - inset, b.bottom - inset), radius, radius, paint)
        }
    }

    override fun setAlpha(alpha: Int) {}
    override fun setColorFilter(colorFilter: ColorFilter?) {}
    @Deprecated("Deprecated in Java")
    override fun getOpacity(): Int = PixelFormat.TRANSLUCENT
}
