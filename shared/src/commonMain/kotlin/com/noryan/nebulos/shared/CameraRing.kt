package com.noryan.nebulos.shared

import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.gestures.waitForUpOrCancellation
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxScope
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Rect
import androidx.compose.ui.geometry.RoundRect
import androidx.compose.ui.geometry.lerp
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.clipPath
import androidx.compose.ui.graphics.lerp as lerpColor
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.layout.LayoutCoordinates
import androidx.compose.ui.layout.onGloballyPositioned
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.util.lerp as lerpFloat

/** The camera hole of the closed Duo held sideways, in points from the screen's right and bottom edges. */
private val CAMERA_FROM_EDGE = 48.dp
private val RING = 42.dp
private val RingColor = Color.White
private val CORONA = 18.dp        // how far the light reaches past the rim

/** The menu button, everywhere: a white glow around the camera hole, like the corona of an eclipse. */
@Composable
fun BoxScope.CameraRing(onTap: () -> Unit) {
    val act by rememberUpdatedState(onTap)
    Box(Modifier.align(Alignment.BottomEnd).padding(end = CAMERA_FROM_EDGE - 28.dp, bottom = CAMERA_FROM_EDGE - 28.dp).size(56.dp)
        .pointerInput(Unit) { awaitEachGesture { awaitFirstDown().consume(); if (waitForUpOrCancellation() != null) act() } }, contentAlignment = Alignment.Center) {
        Canvas(Modifier.size(RING)) {
            val rim = size.minDimension / 2
            val reach = CORONA.toPx()
            // the light: thin circles side by side, white at the rim and fading fast, then slowly
            val step = 0.5.dp.toPx()
            var out = 0f
            while (out < reach) {
                val t = 1f - out / reach
                drawCircle(Color.White, rim + out, alpha = 0.4f * t * t * t, style = Stroke(step * 1.15f))
                out += step
            }
        }
    }
}

/**
 * A menu that grows out of the camera ring: the circle widens into the menu's border ([radius] corners, [edge] its colour), and the menu shows inside it.
 * [content] lays the menu out over the whole screen and puts the modifier it is given on the part the border ends around (none of them: the whole screen).
 */
@Composable
fun CameraReveal(open: Boolean, radius: Dp, edge: Color, content: @Composable (bounds: Modifier) -> Unit) {
    val p by animateFloatAsState(if (open) 1f else 0f, tween(if (open) 150 else 110))
    if (!open && p == 0f) return
    var root by remember { mutableStateOf<LayoutCoordinates?>(null) }
    var target by remember { mutableStateOf<Rect?>(null) }
    Box(Modifier.fillMaxSize().onGloballyPositioned { root = it }.drawWithContent {
        val c = Offset(size.width - CAMERA_FROM_EDGE.toPx(), size.height - CAMERA_FROM_EDGE.toPx())
        val half = RING.toPx() / 2
        val to = target ?: Rect(Offset.Zero, size)
        val now = lerp(Rect(c, half), to, p)
        val corner = lerpFloat(half, radius.toPx(), p)
        val shape = Path().apply { addRoundRect(RoundRect(now, CornerRadius(corner))) }
        clipPath(shape) {
            drawRect(Color.Black, alpha = (p * 3f).coerceAtMost(1f))
            this@drawWithContent.drawContent()
        }
        val line = 2.dp.toPx()
        drawRoundRect(lerpColor(RingColor, edge, p), now.topLeft + Offset(line / 2, line / 2), androidx.compose.ui.geometry.Size(now.width - line, now.height - line), CornerRadius(corner), Stroke(line))
    }) {
        content(Modifier.onGloballyPositioned { at -> root?.let { target = it.localBoundingBoxOf(at, clipBounds = false) } })
    }
}
