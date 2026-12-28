package com.noryan.nebulos.shared

import androidx.compose.foundation.gestures.detectVerticalDragGestures
import androidx.compose.animation.core.animateTo
import androidx.compose.animation.core.calculateTargetValue
import androidx.compose.animation.core.animateFloat
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.focusGroup
import androidx.compose.foundation.focusable
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.interaction.collectIsFocusedAsState
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyListScope
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.GridItemSpan
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items as gridItems
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.pulltorefresh.PullToRefreshBox
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.focusProperties
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.input.key.*
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.layout.LayoutCoordinates
import androidx.compose.ui.layout.layout
import androidx.compose.ui.layout.onGloballyPositioned
import androidx.compose.ui.layout.onSizeChanged
import androidx.compose.ui.layout.positionInParent
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.zIndex
import com.noryan.nebulos.api.ui.CoverGlow
import com.noryan.nebulos.api.ui.coverGlow
import com.noryan.nebulos.api.ui.glowRings
import kotlinx.coroutines.launch


/** What the home screen needs to know about a game: nothing from the Android database. */
data class ShelfGame(val id: Long, val title: String, val fileName: String, val system: String)

/** Where the home screen gets a game's pictures. Android reads the box-art folders; iOS reads the app's own storage. */
interface ShelfArt {
    /** The square cover (the clean one when there is one). */
    fun cover(g: ShelfGame): ImageBitmap?
    /** The layered cover (art, logo), or null. */
    fun depth(g: ShelfGame): Pair<ImageBitmap, ImageBitmap>?
}
object NoShelfArt : ShelfArt { override fun cover(g: ShelfGame): ImageBitmap? = null; override fun depth(g: ShelfGame): Pair<ImageBitmap, ImageBitmap>? = null }

/** The Jak and Daxter J drawn by the platform; without it a plain letter is shown. */
val LocalJakMark = androidx.compose.runtime.staticCompositionLocalOf<(@Composable () -> Unit)?> { null }

/** java.util.Random's numbers, so the star sky is the same on both platforms. */
class JavaRandom(seed: Long) {
    private var s = (seed xor 0x5DEECE66DL) and ((1L shl 48) - 1)
    private fun next(bits: Int): Int { s = (s * 0x5DEECE66DL + 0xBL) and ((1L shl 48) - 1); return (s ushr (48 - bits)).toInt() }
    fun nextFloat(): Float = next(24) / (1 shl 24).toFloat()
    fun nextInt(bound: Int): Int {
        var r = next(31); val m = bound - 1
        if (bound and m == 0) return ((bound.toLong() * r.toLong()) shr 31).toInt()
        var u = r
        while (true) { r = u % bound; if (u - r + m >= 0) break; u = next(31) }
        return r
    }
}

/** How far every coverglow colour is mixed toward white. */
const val GLOW_LIGHTEN = 0.22f

/**
 * Like a TV's ambient backlight: the colours along the cover's edge, as nine stops round it clockwise from the right-hand edge (right, bottom-right, bottom, bottom-left, left, top-left, top,
 * top-right, right again), each brightened and lightened toward white so it glows. Null (a plain white halo) when the game has no art.
 */
fun edgeColors(art: ImageBitmap?): List<Color>? {
    art ?: return null
    val n = 24
    // the art scaled down to n x n (smoothly), then read back pixel by pixel
    val small = ImageBitmap(n, n)
    androidx.compose.ui.graphics.Canvas(small).drawImageRect(art, androidx.compose.ui.unit.IntOffset.Zero, androidx.compose.ui.unit.IntSize(art.width, art.height),
        androidx.compose.ui.unit.IntOffset.Zero, androidx.compose.ui.unit.IntSize(n, n), androidx.compose.ui.graphics.Paint().apply { filterQuality = androidx.compose.ui.graphics.FilterQuality.Medium })
    val px = IntArray(n * n); small.readPixels(px)
    fun avg(cx: Int, cy: Int): Color {
        var r = 0f; var g = 0f; var b = 0f; var c = 0
        for (y in cy - 3..cy + 3) for (x in cx - 3..cx + 3) {
            if (x !in 0 until n || y !in 0 until n) continue
            if (x in 3 until n - 3 && y in 3 until n - 3) continue      // only the outer band
            val p = px[y * n + x]
            if ((p ushr 24) < 40) continue
            r += (p shr 16) and 255; g += (p shr 8) and 255; b += p and 255; c++
        }
        if (c == 0) return Color.White
        val (h, sat, v) = rgbToHsv((r / c) / 255f, (g / c) / 255f, (b / c) / 255f)
        val s2 = (sat * 1.15f).coerceAtMost(1f); val v2 = v.coerceIn(0.92f, 1f)
        return androidx.compose.ui.graphics.lerp(hsvToColor(h, s2, v2), Color.White, GLOW_LIGHTEN)
    }
    val m = n / 2; val e = n - 1
    val right = avg(e, m); val br = avg(e, e); val bottom = avg(m, e); val bl = avg(0, e); val left = avg(0, m); val tl = avg(0, 0); val top = avg(m, 0); val tr = avg(e, 0)
    return listOf(right, br, bottom, bl, left, tl, top, tr, right)
}

private fun rgbToHsv(r: Float, g: Float, b: Float): Triple<Float, Float, Float> {
    val mx = maxOf(r, g, b); val mn = minOf(r, g, b); val d = mx - mn
    val h = when {
        d == 0f -> 0f
        mx == r -> 60f * (((g - b) / d) % 6f)
        mx == g -> 60f * ((b - r) / d + 2f)
        else -> 60f * ((r - g) / d + 4f)
    }.let { if (it < 0f) it + 360f else it }
    return Triple(h, if (mx == 0f) 0f else d / mx, mx)
}

private fun hsvToColor(h: Float, s: Float, v: Float): Color {
    val c = v * s; val x = c * (1f - kotlin.math.abs((h / 60f) % 2f - 1f)); val m = v - c
    val (r, g, b) = when ((h / 60f).toInt() % 6) { 0 -> Triple(c, x, 0f); 1 -> Triple(x, c, 0f); 2 -> Triple(0f, c, x); 3 -> Triple(0f, x, c); 4 -> Triple(x, 0f, c); else -> Triple(c, 0f, x) }
    return Color(r + m, g + m, b + m)
}

/** The focused Timeline game's halo: a soft glow (rings, each wider and fainter) of a steady size and brightness, and small god rays that come out from behind the cover, each in the colour of the border where it leaves, slowly swaying and breathing. */
@Composable
fun HealingGlow(fade: Float, edge: List<Color>?) {
    val tr = androidx.compose.animation.core.rememberInfiniteTransition(label = "glow")
    val drift by tr.animateFloat(0f, 6.2832f, androidx.compose.animation.core.infiniteRepeatable(androidx.compose.animation.core.tween(7000, easing = androidx.compose.animation.core.LinearEasing)), label = "drift")
    // Every selection draws its own rays (this composable enters the composition each time a game is selected): evenly round the cover with some jitter.
    val rays = remember {
        val r = kotlin.random.Random
        List(RAY_COUNT) { floatArrayOf((it + 0.7f * r.nextFloat()) * 6.2832f / RAY_COUNT, (if (it % 3 == 0) 0.085f + 0.045f * r.nextFloat() else 0.025f + 0.03f * r.nextFloat()), 0.5f + 0.5f * r.nextFloat(), r.nextFloat() * 6.2832f, (1 + r.nextInt(2)).toFloat()) }   // angle, half width (radians), length, phase, speed (whole loops, so the 7 s cycle has no jump)
    }
    androidx.compose.foundation.Canvas(Modifier.fillMaxSize()) {
        val w = size.width; val h = size.height
        val mid = androidx.compose.ui.geometry.Offset(w / 2f, h / 2f)
        for (ray in rays) {
            val swing = kotlin.math.sin(drift * ray[4] + ray[3])
            val a = ray[0] + 0.035f * swing
            // how far the cover's (square) edge is from the middle in this direction, and how far past it the ray reaches
            val atEdge = (w / 2f) / maxOf(kotlin.math.abs(kotlin.math.cos(a)), kotlin.math.abs(kotlin.math.sin(a)))
            val end = atEdge + w * RAY_REACH * ray[2] * (0.85f + 0.15f * swing)
            val col = if (edge == null) Color.White else {
                val pos = (((a / 6.2832f) % 1f) + 1f) % 1f * (edge.size - 1)
                val i0 = pos.toInt().coerceAtMost(edge.size - 2)
                androidx.compose.ui.graphics.lerp(edge[i0], edge[i0 + 1], pos - i0)
            }
            val strength = fade * (0.75f + 0.25f * kotlin.math.sin(drift * ray[4] + ray[3] * 2f))
            // a wide faint beam with a narrower, brighter one inside it: soft sides without a blur
            for ((spread, alpha) in listOf(1.7f to 0.12f, 0.8f to 0.22f)) {
                val half = ray[1] * spread
                val far = end / kotlin.math.cos(half)
                val beam = androidx.compose.ui.graphics.Path().apply {
                    moveTo(mid.x, mid.y)
                    lineTo(mid.x + kotlin.math.cos(a - half) * far, mid.y + kotlin.math.sin(a - half) * far)
                    lineTo(mid.x + kotlin.math.cos(a + half) * far, mid.y + kotlin.math.sin(a + half) * far)
                    close()
                }
                drawPath(beam, androidx.compose.ui.graphics.Brush.radialGradient(
                    0f to col.copy(alpha = alpha * strength), atEdge / far to col.copy(alpha = alpha * strength), 1f to col.copy(alpha = 0f), center = mid, radius = far))
            }
        }
        glowRings(46 * 0.62.dp.toPx(), COVER_RADIUS.toPx(), CoverGlow.STRENGTH * fade)
        // the rings are thinnest right at the cover, which reads as a dark hairline: a solid band there (half of it under the cover) joins the glow to the art
        val join = if (edge == null) androidx.compose.ui.graphics.SolidColor(Color.White)
        else androidx.compose.ui.graphics.Brush.sweepGradient(*edge.mapIndexed { n, c -> n / (edge.size - 1f) to c }.toTypedArray(), center = mid)
        drawRoundRect(join, cornerRadius = androidx.compose.ui.geometry.CornerRadius(COVER_RADIUS.toPx()), alpha = 0.75f * fade, style = androidx.compose.ui.graphics.drawscope.Stroke(width = 4.dp.toPx()))
    }
}

/** The corner radius of the covers on the home screen (and of what is drawn on or round them). */
val IDLE_DRIFT_DP = floatArrayOf(3f, 7f, 13f)      // dp per second, far / middle / near layer
const val GROW_MS = 300      // the selected game growing, its glow, and its background image zooming out: always the same
const val CAMERA_MS = 500
private const val MAGNET_STIFFNESS = 140f      // the pull that settles a finger-scrolled strip on a game: higher = snappier
val FLOAT_EASING = androidx.compose.animation.core.CubicBezierEasing(0.1f, 0.85f, 0.2f, 1f)
val COVER_RADIUS = 11.dp

const val RAY_COUNT = 12
const val RAY_REACH = 0.24f     // the longest ray, past the cover's edge, as a part of the cover's width

/** How large the timeline is drawn (the stars behind it are not affected): below 1 the camera stands further from it. */
const val CAMERA_ZOOM = 0.9f

/**
 * The Timeline view (Zelda games only for now): the games in the order of the Zelda timeline from left to right, joined by white lines (one tile long) that draw outward,
 * left to right, when the view opens. After Ocarina of Time the line splits into three (Wind Waker up, A Link to the Past straight on, Majora's Mask down), all three
 * in one column. The strip is wider than the screen: it scrolls sideways as the focus moves. A stack of games shares one place: up / down flips through it.
 */
/**
 * Darkens what is drawn (the covers and their lines, not the stars behind them) away from the selected game, which is always in the middle of the screen:
 * nothing at the edges of its square ([selected] wide), [EDGE_SHADE] black at the edges of the screen.
 */
fun Modifier.edgeShade(selected: androidx.compose.ui.unit.Dp): Modifier = this
    .graphicsLayer { compositingStrategy = androidx.compose.ui.graphics.CompositingStrategy.Offscreen }      // a layer of its own, so SrcAtop below only touches its pixels
    .drawWithContent {
        drawContent()
        val w = size.width; val h = size.height
        val half = selected.toPx() / 2f
        val l = w / 2f - half; val r = w / 2f + half; val t = h / 2f - half; val b = h / 2f + half
        val none = Color.Transparent; val dark = Color.Black.copy(alpha = EDGE_SHADE)
        fun o(x: Float, y: Float) = androidx.compose.ui.geometry.Offset(x, y)
        // one four-cornered piece for each side of the square, out to that side of the screen; they meet on the lines from corner to corner
        fun side(a: androidx.compose.ui.geometry.Offset, b1: androidx.compose.ui.geometry.Offset, c: androidx.compose.ui.geometry.Offset, d: androidx.compose.ui.geometry.Offset, brush: androidx.compose.ui.graphics.Brush) =
            drawPath(androidx.compose.ui.graphics.Path().apply { moveTo(a.x, a.y); lineTo(b1.x, b1.y); lineTo(c.x, c.y); lineTo(d.x, d.y); close() }, brush, blendMode = androidx.compose.ui.graphics.BlendMode.SrcAtop)
        side(o(0f, 0f), o(l, t), o(l, b), o(0f, h), androidx.compose.ui.graphics.Brush.horizontalGradient(listOf(dark, none), startX = 0f, endX = l))
        side(o(w, 0f), o(r, t), o(r, b), o(w, h), androidx.compose.ui.graphics.Brush.horizontalGradient(listOf(none, dark), startX = r, endX = w))
        side(o(0f, 0f), o(w, 0f), o(r, t), o(l, t), androidx.compose.ui.graphics.Brush.verticalGradient(listOf(dark, none), startY = 0f, endY = t))
        side(o(0f, h), o(w, h), o(r, b), o(l, b), androidx.compose.ui.graphics.Brush.verticalGradient(listOf(none, dark), startY = b, endY = h))
    }

const val EDGE_SHADE = 0.8f

/** How far from the middle line (1 = the top or bottom edge) the stars start to dim, and where they would be fully black. */
const val STAR_COUNT = 138
const val STAR_FADE_FROM = 0.4f
const val STAR_FADE_TO = 0.92f

/** Deep-space backdrop for the Timeline: pure black and three layers of stars that drift slower than the strip (parallax) and twinkle. Every other star is white; the rest each have one of the coverglow colours of the games' covers. They fade to black toward the top and bottom of the screen. */
/** The star sky is shared by the home screen and Settings (one is on screen at a time), so the stars stay where they were when you go from one to the other. */
val starScroll = androidx.compose.foundation.ScrollState(0)
val starIdle = androidx.compose.runtime.mutableFloatStateOf(0f)

@Composable
fun SpaceBackdrop(scroll: androidx.compose.foundation.ScrollState, extraTop: androidx.compose.ui.unit.Dp = 0.dp, games: List<ShelfGame> = emptyList(), tick: Int = 0, shelfArt: ShelfArt = NoShelfArt) {
    // The coverglow colours of every cover, one list per game with art; read off the UI thread, the stars are white until then.
    val palette by androidx.compose.runtime.produceState(emptyList<List<Color>>(), games, tick) {
        value = kotlinx.coroutines.withContext(kotlinx.coroutines.Dispatchers.Default) {
            games.mapNotNull { edgeColors(shelfArt.cover(it)) }
        }
    }
    // which cover and which of its colours each star takes: picked once, so a star keeps its colour
    val picks = remember { val r = JavaRandom(11); List(STAR_COUNT) { r.nextInt(Int.MAX_VALUE) to r.nextInt(Int.MAX_VALUE) } }
    val stars = remember {
        val r = JavaRandom(7)
        List(STAR_COUNT) { floatArrayOf(r.nextFloat(), r.nextFloat(), 0.5f + r.nextFloat() * 1.3f, r.nextInt(3).toFloat(), r.nextFloat() * 6.28f, r.nextInt(5).toFloat()) }
    }
    val tw by androidx.compose.animation.core.rememberInfiniteTransition(label = "stars").animateFloat(0f, 6.2832f,
        androidx.compose.animation.core.infiniteRepeatable(androidx.compose.animation.core.tween(6000, easing = androidx.compose.animation.core.LinearEasing)), label = "tw")
    // Slow drift from right to left, always running; nearer layers drift faster. The stars follow the camera exactly (no lag).
    val idle = starIdle
    LaunchedEffect(Unit) {
        var last = androidx.compose.runtime.withFrameNanos { it }
        while (true) androidx.compose.runtime.withFrameNanos { now ->
            idle.floatValue = (idle.floatValue + ((now - last) / 1e9f).coerceIn(0f, 0.1f)) % 100000f; last = now
        }
    }
    androidx.compose.foundation.Canvas(Modifier.fillMaxWidth().fillMaxHeight().layout { m, c -> val extra = extraTop.roundToPx(); val pl = m.measure(c.copy(maxHeight = c.maxHeight + extra, minHeight = c.maxHeight + extra)); layout(pl.width, pl.height - extra) { pl.place(0, -extra) } }) {
        drawRect(androidx.compose.ui.graphics.Brush.verticalGradient(listOf(Color.Black, Color.Black, Color.Black)))
        val w = size.width; val h = size.height
        val sx = scroll.value.toFloat()
        val speeds = floatArrayOf(0.03f, 0.07f, 0.13f)      // how far each star layer follows the scroll (halved)
        val midY = (h + extraTop.toPx()) / 2f; val halfY = h - midY   // the middle of the visible screen (the canvas reaches extraTop above it)
        stars.forEachIndexed { i, s ->
            val layer = s[3].toInt()
            val x = (((s[0] * w - sx * speeds[layer] - idle.floatValue * IDLE_DRIFT_DP[layer] * density) % w) + w) % w      // wraps round: the sky loops for ever
            val a = (0.82f + 0.18f * (0.5f + 0.5f * kotlin.math.sin(tw * (1 + layer) + s[4]))) * (0.5f + 0.25f * layer)
            val y = s[1] * h
            // full brightness across the middle, dimming toward the top and bottom only (not the sides)
            val edge = ((kotlin.math.abs(y - midY) / halfY - STAR_FADE_FROM) / (STAR_FADE_TO - STAR_FADE_FROM)).coerceIn(0f, 1f)
            val fade = 1f - edge * edge * (3f - 2f * edge)
            val cover = if (i % 2 == 0 || palette.isEmpty()) null else palette[picks[i].first % palette.size]   // half of them stay white
            val colour = cover?.let { it[picks[i].second % it.size] } ?: Color.White
            drawCircle(colour.copy(alpha = a.coerceIn(0f, 1f) * fade), s[2] * (0.6f + 0.3f * layer) * density, androidx.compose.ui.geometry.Offset(x, y))
        }
    }
}

/** The game the Timeline last had selected: kept outside the screen so coming back from Settings (or a game) opens on the same place. */
var lastTimelineGame: Long? = null

/** Settings must leave the home screen exactly as it was: whether it was zoomed out, and that its lines have been drawn already. */
var overviewOn = false
var timelineDrawn = false

@Composable
fun TimelineView(specs: List<TimelineSpec>, games: List<ShelfGame>, tick: Int, shelfArt: ShelfArt, tileFocus: HashMap<Long, FocusRequester>, onFocused: (ShelfGame) -> Unit, onOpen: (ShelfGame) -> Unit,
    /** Played by finger (no controller): each game grows and glows by how near the middle of the screen it is, and the strip settles on the nearest one. */
    touch: Boolean = false) {
    val shown = remember(specs, games) { specs.map { it.installed(games) } }
    // the map remembers places by number: it starts afresh when the number of places changes (a game added or taken off)
    androidx.compose.runtime.key(shown.sumOf { it.nodes.size }) { TimelineMap(specs, shown, games, tick, shelfArt, tileFocus, onFocused, onOpen, touch) }
}

@Composable
private fun TimelineMap(specs: List<TimelineSpec>, shown: List<TimelineSpec>, games: List<ShelfGame>, tick: Int, shelfArt: ShelfArt, tileFocus: HashMap<Long, FocusRequester>, onFocused: (ShelfGame) -> Unit, onOpen: (ShelfGame) -> Unit,
    /** Played by finger (no controller): each game grows and glows by how near the middle of the screen it is, and the strip settles on the nearest one. */
    touch: Boolean) {
    // All the timelines are on one screen, one below the other (the first spec on top). Every place gets a global index; [Place.sec] is the timeline it belongs to.
    val places = remember(shown) { shown.flatMapIndexed { si, sp -> sp.nodes.map { TimelinePlace(it, si) } } }
    val edges = remember(shown) { var off = 0; shown.flatMap { sp -> sp.edges.map { (a, b) -> (a + off) to (b + off) }.also { off += sp.nodes.size } } }
    val arcs = remember(shown) { var off = 0; buildMap { shown.forEach { sp -> sp.arcs.forEach { (e, side) -> put((e.first + off) to (e.second + off), side) }; off += sp.nodes.size } } }
    val owned = remember(specs, games) { specs.map { sp -> games.filter { sp.owns(it.title) } } }
    // For each place the games that fit its fragments (the shortest title for a fragment: the original, not its 3D / HD remake)
    val found = remember(owned, places) {
        places.map { pl ->
            val mine = owned[pl.sec]
            pl.node.keys.mapNotNull { k0 ->
                val fits = mine.filter { keyFits(k0, it) }
                if (k0.substringAfterLast(':').startsWith("=")) fits.firstOrNull() else fits.minByOrNull { it.title.length }
            }
        }
    }
    val stages = remember { edges.maxOf { places[it.first].node.col }.toInt() + 1 }
    val draw = remember { androidx.compose.animation.core.Animatable(if (timelineDrawn) 1f else 0f) }
    LaunchedEffect(Unit) { if (!timelineDrawn) { draw.animateTo(1f, androidx.compose.animation.core.tween(stages * 260, easing = androidx.compose.animation.core.LinearEasing)); timelineDrawn = true } }
    // Take focus for the first game as soon as its tile exists (a cold start composes the strip before the tiles can be focused, so retry a few times).
    LaunchedEffect(found) {
        val back = lastTimelineGame
        val g = found.firstOrNull { l -> back != null && l.any { it.id == back } }?.first() ?: found.firstOrNull { it.isNotEmpty() }?.first() ?: return@LaunchedEffect
        repeat(30) {
            kotlinx.coroutines.delay(80)
            if (runCatching { tileFocus[g.id]?.requestFocus() }.getOrNull() == true) return@LaunchedEffect
        }
    }
    val tilt = remember { mutableStateOf(androidx.compose.ui.geometry.Offset.Zero) }     // the covers never move with the device: the accelerometer is not read
    var selected by remember { mutableStateOf(found.indexOfFirst { l -> lastTimelineGame != null && l.any { it.id == lastTimelineGame } }.takeIf { it >= 0 } ?: found.indexOfFirst { it.isNotEmpty() }.coerceAtLeast(0)) }      // the focused place (index into places); starts on the game that was selected before
    // The selection moves only when Nebulos itself moves it. Android hands the focus to the leftmost cover on the screen when the home screen comes back
    // from a game, which used to select a game two places to the left: such focus is sent back to the selected cover (and the camera is centred again).
    val wanted = remember { intArrayOf(-1) }
    var recentre by remember { mutableStateOf(0) }
    val flips = remember { HashMap<Int, (Boolean) -> Unit>() }      // each stack's flip, for MenuPad
    fun focusPlace(i: Int) { wanted[0] = i; runCatching { tileFocus[found[i][0].id]?.requestFocus() } }
    var grown by remember { mutableStateOf(if (lastTimelineGame != null) selected else -1) }      // coming back (from Settings or a game) the selected game is already at its full size     // the place shown at the selected size: set once the camera has centred it     // false until a tile takes focus: until then every tile shows at the unselected size, so the selected one grows (with its art zoom) when it is focused
    val scroll = starScroll
    // Select toggles the overview: the camera pulls back to 3x as far and the whole timeline shrinks to a third (the selected game stays in the middle).
    var overview by remember { mutableStateOf(overviewOn) }
    val zoomedByA = remember { booleanArrayOf(false) }
    val selectHeld = remember { booleanArrayOf(false) }
    LaunchedEffect(overview) { overviewOn = overview }
    val zoomOut by androidx.compose.animation.core.animateFloatAsState(if (overview) 1f / 3f else 1f, androidx.compose.animation.core.tween(500, easing = FLOAT_EASING), label = "overview")
    val firstScroll = remember { booleanArrayOf(true) }
    val density = androidx.compose.ui.platform.LocalDensity.current
    androidx.compose.foundation.layout.BoxWithConstraints(Modifier.fillMaxSize()) {
        val nearTile = minOf(maxWidth / 5.2f, (maxHeight - 74.dp) / 4.1f) * 1.32f      // a cover's size before the camera's distance
        val tile = nearTile * CAMERA_ZOOM
        val vgap = -tile * 0.4f      // negative: the top and bottom lines sit 0.6 of a tile from the middle one, closer than a tile (the games are spread along the line instead)
        val sidePad = (maxWidth - tile) / 2f          // room on both ends so even the first and last game can sit in the middle of the screen
        val stripW = tile * (places.maxOf { it.node.col } * COL_STEP + 2f)
        val contentW = sidePad * 2 + stripW
        val secStep = maxOf(nearTile * 2.15f, (maxHeight + nearTile) / 2f + 8.dp) * 1.5f * CAMERA_ZOOM       // from one timeline's middle line to the next one's: far enough that the next middle line stays off the screen
        fun xOf(col: Float) = sidePad + tile * (col * COL_STEP)
        // The timelines form a loop: the one below the last is the first again, the one above the first is the last. The camera keeps moving the same way (down past the last timeline arrives
        // at the first one from below), so each timeline is drawn at its nearest place relative to the selected one and the selected one's place keeps counting up or down.
        val activeSecs = places.indices.filter { found[it].isNotEmpty() }.map { places[it].sec }.distinct().sorted()
        val nAct = maxOf(1, activeSecs.size)
        fun cyc(d: Int): Int { var x = ((d % nAct) + nAct) % nAct; if (x > nAct / 2) x -= nAct; return x }
        val selPos = activeSecs.indexOf(places[selected].sec).coerceAtLeast(0)
        val virt = remember { intArrayOf(selPos, selPos) }      // [the selected timeline's place on the endless line, the timeline it was in last]
        if (virt[1] != selPos) { virt[0] += cyc(selPos - virt[1]); virt[1] = selPos }
        fun yOf(sec: Int, row: Int) = secStep * (virt[0] + cyc(activeSecs.indexOf(sec).coerceAtLeast(0) - selPos)).toFloat() + (tile + vgap) * row.toFloat()
        // The focused game is kept in the middle of the screen sideways. Up and down it stays put (the middle line is already centred); only when a game on the top or
        // bottom branch grows (it gets 50 % bigger) is the strip nudged just far enough that the game is not cut off.
        // By finger: the strip is scrolled to [stopOf] a place when that place is in the middle.
        val tilePx = with(density) { tile.toPx() }
        fun stopOf(i: Int) = tilePx * places[i].node.col * COL_STEP
        // ([touch] = there is nothing but the screen; else it starts with a drag on the screen and ends with the next button, as on the Nova)
        var dragged by remember { mutableStateOf(false) }
        val byFinger = (touch || dragged) && !overview
        fun nearest(x: Float): Int? = places.indices.filter { found[it].isNotEmpty() && places[it].sec == places[selected].sec }.minByOrNull { kotlin.math.abs(stopOf(it) - x) }
        val dragging = remember { booleanArrayOf(false) }      // the finger (or its fling) is moving the strip
        val picked = remember { intArrayOf(-1) }      // the selection the finger's scrolling made: the camera must not move for it
        LaunchedEffect(scroll) { scroll.interactionSource.interactions.collect { if (it is androidx.compose.foundation.interaction.DragInteraction.Start) { dragging[0] = true; dragged = true } } }
        LaunchedEffect(byFinger, tilePx, selected) {
            if (!byFinger) return@LaunchedEffect
            androidx.compose.runtime.snapshotFlow { scroll.value }.collect { x ->
                val to = if (dragging[0]) nearest(x.toFloat()) else null
                if (to != null && to != selected) { picked[0] = to; wanted[0] = -1; selected = to; grown = to; lastTimelineGame = found[to][0].id; onFocused(found[to][0]) }
            }
        }
        // The magnet: a drag or a flick always comes to rest with a game in the middle (the one nearest to where the flick would have ended).
        val decay = androidx.compose.animation.rememberSplineBasedDecay<Float>()
        val normalFling = androidx.compose.foundation.gestures.ScrollableDefaults.flingBehavior()
        // The magnet outlives a change of size (the screen turning), so it asks for these each time. (rememberUpdatedState would keep the first
        // ones: references to the same local function compare as equal.)
        val latest = remember { arrayOfNulls<Any>(2) }
        latest[0] = { x: Float -> nearest(x) }; latest[1] = { i: Int -> stopOf(i) }
        val magnet = remember(decay) {
            object : androidx.compose.foundation.gestures.FlingBehavior {
                override suspend fun androidx.compose.foundation.gestures.ScrollScope.performFling(initialVelocity: Float): Float {
                    try {
                        @Suppress("UNCHECKED_CAST") val near = latest[0] as (Float) -> Int?
                        @Suppress("UNCHECKED_CAST") val stop = latest[1] as (Int) -> Float
                        var at = scroll.value.toFloat()
                        val to = near(decay.calculateTargetValue(at, initialVelocity)) ?: return initialVelocity
                        val goal = stop(to).coerceIn(0f, scroll.maxValue.toFloat())
                        // (no faster at the start than the spring can stop from without going past)
                        val limit = kotlin.math.abs(goal - at) * kotlin.math.sqrt(MAGNET_STIFFNESS)
                        androidx.compose.animation.core.AnimationState(at, initialVelocity.coerceIn(-limit, limit))
                            .animateTo(goal, androidx.compose.animation.core.spring(1f, MAGNET_STIFFNESS, 0.5f)) { scrollBy(value - at); at = value }
                        return 0f
                    } finally { dragging[0] = false }
                }
            }
        }
        LaunchedEffect(selected, scroll.maxValue) {
            if (picked[0] == selected) { picked[0] = -1; return@LaunchedEffect }
            val target = (xOf(places[selected].node.col) + tile / 2f - maxWidth / 2f).let { with(density) { it.roundToPx() } }.coerceIn(0, scroll.maxValue)
            // The camera moves first; only when it has arrived does the selected game grow (the old one shrinks at once). Moving quickly, the camera keeps up and the growing waits for a pause.
            if (firstScroll[0] && scroll.maxValue > 0) { firstScroll[0] = false; scroll.scrollTo(target); grown = selected; return@LaunchedEffect }      // coming back: no sweep from the start
            grown = -1
            firstScroll[0] = false
            // Floaty: starts fast at once, then only slows down until it arrives; the growing starts while the camera is still gliding in.
            launch { kotlinx.coroutines.delay(200L); grown = selected }
            scroll.animateScrollTo(target, androidx.compose.animation.core.tween(CAMERA_MS, easing = FLOAT_EASING))
            grown = selected
        }
        LaunchedEffect(recentre) {
            if (recentre == 0) return@LaunchedEffect
            kotlinx.coroutines.delay(60)      // after the scroll that the stray focus itself asked for
            val target = (xOf(places[selected].node.col) + tile / 2f - maxWidth / 2f).let { with(density) { it.roundToPx() } }.coerceIn(0, scroll.maxValue)
            scroll.scrollTo(target)
            grown = selected
        }
        // The whole strip slides up or down so the selected game is always in the middle of the screen (the middle line is already there).
        val shiftTarget = maxHeight / 2f - (yOf(places[selected].sec, places[selected].node.row) + tile / 2f)
        val shift by androidx.compose.animation.core.animateDpAsState(shiftTarget, androidx.compose.animation.core.tween(CAMERA_MS, easing = FLOAT_EASING), label = "shift")
        SpaceBackdrop(scroll, 64.dp, games, tick, shelfArt)      // reaches up behind the HUD bar, which has no background of its own
        // Moving between places: left / right go to the previous / next game in time within the current timeline, whichever line it is on (every place has its own column, so the columns are the
        // order). Up / down go to the timeline above / below (the nearest game by column); on a stack they flip it first and leave it only past its first / last game. Places with no game are skipped.
        fun hop(down: Boolean): Boolean {
            val cur = places[selected]
            if (activeSecs.size < 2) return false
            val sec = activeSecs[(activeSecs.indexOf(cur.sec) + (if (down) 1 else -1) + activeSecs.size) % activeSecs.size]      // past the last timeline loops to the first, and the other way round
            val to = places.indices.filter { places[it].sec == sec && found[it].isNotEmpty() }
                .minWithOrNull(compareBy({ kotlin.math.abs(places[it].node.col - cur.node.col) }, { places[it].node.col })) ?: return false
            focusPlace(to)
            return true
        }
        fun neighbour(key: Key): Int? {
            val cur = places[selected]
            val idx = places.indices.filter { found[it].isNotEmpty() && it != selected && places[it].sec == cur.sec }
            return when (key) {
                Key.DirectionRight -> idx.filter { places[it].node.col > cur.node.col }.minByOrNull { places[it].node.col }
                Key.DirectionLeft -> idx.filter { places[it].node.col < cur.node.col }.maxByOrNull { places[it].node.col }
                else -> null
            }
        }
        // The same moves for a controller that does not send key events (the iPhone). The selection is set directly, like a tap.
        fun pick(to: Int) { wanted[0] = -1; selected = to; lastTimelineGame = found[to][0].id; onFocused(found[to][0]) }
        fun sideways(right: Boolean): Int? {
            val key = if (right) Key.DirectionRight else Key.DirectionLeft
            val sameLine = places.indices.filter { found[it].isNotEmpty() && places[it].sec == places[selected].sec && it != selected }
            return neighbour(key) ?: if (right) sameLine.minByOrNull { places[it].node.col }?.takeIf { places[it].node.col < places[selected].node.col }
                else sameLine.maxByOrNull { places[it].node.col }?.takeIf { places[it].node.col > places[selected].node.col }
        }
        MenuPad.Handler { b ->
            dragged = false
            if (found.getOrNull(selected).isNullOrEmpty()) return@Handler false
            when (b) {
                MenuButton.LEFT, MenuButton.RIGHT -> sideways(b == MenuButton.RIGHT)?.let(::pick)
                MenuButton.UP, MenuButton.DOWN -> {
                    val down = b == MenuButton.DOWN
                    if (found[selected].size > 1) flips[selected]?.invoke(down)
                    else if (activeSecs.size >= 2) {
                        val cur = places[selected]
                        val sec = activeSecs[(activeSecs.indexOf(cur.sec) + (if (down) 1 else -1) + activeSecs.size) % activeSecs.size]
                        places.indices.filter { places[it].sec == sec && found[it].isNotEmpty() }
                            .minWithOrNull(compareBy({ kotlin.math.abs(places[it].node.col - cur.node.col) }, { places[it].node.col }))?.let(::pick)
                    }
                }
                MenuButton.A -> if (overview) overview = false else onOpen(found[selected].firstOrNull { it.id == lastTimelineGame } ?: found[selected][0])
                MenuButton.SELECT -> overview = !overview
                else -> return@Handler false
            }
            true
        }
        val fingerA = remember { booleanArrayOf(false) }
        val nav = Modifier.onPreviewKeyEvent { e ->
            // the first A after a drag opens the game in the middle, wherever the focus was left
            if (e.key == Key.ButtonA && (dragged || fingerA[0]) && !overview && !found.getOrNull(selected).isNullOrEmpty()) {
                if (e.type == KeyEventType.KeyDown) { fingerA[0] = true; dragged = false }
                else if (fingerA[0]) { fingerA[0] = false; onOpen(found[selected].firstOrNull { it.id == lastTimelineGame } ?: found[selected][0]) }
                return@onPreviewKeyEvent true
            }
            if (dragged && e.type == KeyEventType.KeyDown) dragged = false
            if (e.key == Key.ButtonA && (overview || zoomedByA[0])) {      // A while zoomed out: straight back in (its release is eaten too, so the game does not open)
                if (e.type == KeyEventType.KeyDown) { if (overview) { overview = false; zoomedByA[0] = true } } else zoomedByA[0] = false
                return@onPreviewKeyEvent true
            }
            if (e.key == Key.ButtonSelect) { if (e.type == KeyEventType.KeyDown) { if (!selectHeld[0]) overview = !overview; selectHeld[0] = true } else selectHeld[0] = false; return@onPreviewKeyEvent true }
            val up = e.key == Key.DirectionUp; val down = e.key == Key.DirectionDown
            if (!(e.key == Key.DirectionLeft || e.key == Key.DirectionRight || up || down)) return@onPreviewKeyEvent false
            if ((up || down) && found[selected].size > 1) return@onPreviewKeyEvent false      // a stack's own handler cycles its versions (never hops)
            if (up || down) { if (e.type == KeyEventType.KeyDown) hop(down); return@onPreviewKeyEvent true }
            // At either end of a timeline, round to the other end of that same timeline (right at the end: the first game; left at the start: the last one).
            val sameLine = places.indices.filter { found[it].isNotEmpty() && places[it].sec == places[selected].sec && it != selected }
            val to = neighbour(e.key) ?: if (e.key == Key.DirectionRight) sameLine.minByOrNull { places[it].node.col }?.takeIf { places[it].node.col < places[selected].node.col }
                else sameLine.maxByOrNull { places[it].node.col }?.takeIf { places[it].node.col > places[selected].node.col }
            if (e.type == KeyEventType.KeyDown && to != null) focusPlace(to)
            true
        }
        // The energy orb: a small glowing ball that travels along the timeline from the game you leave to the one you select, in step with the camera.
        val orb = remember { androidx.compose.animation.core.Animatable(1f) }
        val orbFrom = remember { intArrayOf(selected) }; val orbTo = remember { intArrayOf(selected) }
        val orbLast = remember { floatArrayOf(Float.NaN, Float.NaN) }      // where the orb was drawn last (a move that interrupts a flight starts from there)
        val orbStart = remember { floatArrayOf(Float.NaN, Float.NaN) }
        LaunchedEffect(selected) {
            if (selected == orbTo[0]) return@LaunchedEffect
            if (orb.value < 1f && !orbLast[0].isNaN()) { orbStart[0] = orbLast[0]; orbStart[1] = orbLast[1] } else { orbStart[0] = Float.NaN }
            orbFrom[0] = orbTo[0]; orbTo[0] = selected
            orb.snapTo(0f)
            orb.animateTo(1f, androidx.compose.animation.core.tween(CAMERA_MS, easing = FLOAT_EASING))
        }
        // The colour each game's line leaves with (its right-hand cover glow colour) and arrives with (its left-hand one).
        val lineColors by androidx.compose.runtime.produceState(emptyList<Pair<Color, Color>>(), found, tick) {
            value = kotlinx.coroutines.withContext(kotlinx.coroutines.Dispatchers.Default) {
                found.map { g -> g.firstOrNull()?.let { x -> edgeColors(shelfArt.cover(x)) }?.let { it[4] to it[0] } ?: (Color.White to Color.White) }
            }
        }
        val halfViewPx = with(density) { maxWidth.toPx() } / 2f
        Box(Modifier.fillMaxSize().then(nav).edgeShade(tile * 1.5f / zoomOut).horizontalScroll(scroll, flingBehavior = if (byFinger) magnet else normalFling)) {
            Box(Modifier.width(contentW).fillMaxHeight().graphicsLayer {
                scaleX = zoomOut; scaleY = zoomOut
                transformOrigin = androidx.compose.ui.graphics.TransformOrigin((scroll.value + halfViewPx) / size.width, 0.5f)      // zooms about the middle of the screen
            }.offset(y = shift)) {
                androidx.compose.foundation.Canvas(Modifier.fillMaxSize()) {
                    edges.forEach { (a, b) ->
                        val pf = places[a]; val pt = places[b]; val from = pf.node; val to = pt.node
                        val arc = arcs[a to b]
                        // (an arc passes several columns: it draws itself over as many stages)
                        val p = ((draw.value * stages - from.col.toInt()) / (if (arc != null) to.col - from.col else 1f)).coerceIn(0f, 1f)
                        if (p > 0f) {
                            // A smooth line from the right side of one game to the left side of the next: level at both ends, one gentle S-curve between them when the rows differ.
                            // An arc starts and ends on the covers' top or bottom edge, in the middle.
                            val edge = tile * ((arc ?: 0) * 0.5f)
                            val x0 = (xOf(from.col) + if (arc != null) tile / 2f else tile).toPx(); val y0 = (yOf(pf.sec, from.row) + tile / 2f + edge).toPx()
                            val x2 = (xOf(to.col) + if (arc != null) tile / 2f else 0.dp).toPx(); val y2 = (yOf(pt.sec, to.row) + tile / 2f + edge).toPx()
                            val path = androidx.compose.ui.graphics.Path().apply {
                                moveTo(x0, y0)
                                if (arc != null) arcTo(x0, y0, x2, y2, arc * (tile * ARC_LIFT).toPx(), (tile * ARC_CORNER).toPx()) else
                                if (y0 == y2) lineTo(x2, y2) else { val dx = (x2 - x0) * 0.5f; cubicTo(x0 + dx, y0, x2 - dx, y2, x2, y2) }
                            }
                            val pm = androidx.compose.ui.graphics.PathMeasure().apply { setPath(path, false) }
                            val part = androidx.compose.ui.graphics.Path()
                            pm.getSegment(0f, pm.length * p, part, true)
                            // Fades from the cover glow colour of one game into the next one's; drawn as a wide faint glow, a nearer glow and a thin soft core.
                            val c0 = lineColors.getOrNull(a)?.second ?: Color.White; val c1 = lineColors.getOrNull(b)?.first ?: Color.White
                            val brush = androidx.compose.ui.graphics.Brush.linearGradient(listOf(c0, c1), androidx.compose.ui.geometry.Offset(x0, y0), androidx.compose.ui.geometry.Offset(x2, y2))
                            fun round(w: Float) = androidx.compose.ui.graphics.drawscope.Stroke(width = w, cap = androidx.compose.ui.graphics.StrokeCap.Round, join = androidx.compose.ui.graphics.StrokeJoin.Round)
                            drawPath(part, brush, alpha = 0.10f, style = round(16.dp.toPx()))
                            drawPath(part, brush, alpha = 0.18f, style = round(8.dp.toPx()))
                            drawPath(part, brush, alpha = 0.50f, style = round(2.5.dp.toPx()))
                        }
                    }
                    val t = orb.value
                    if (t < 1f && orbFrom[0] != orbTo[0]) {
                        fun centre(i: Int) = androidx.compose.ui.geometry.Offset((xOf(places[i].node.col) + tile / 2f).toPx(), (yOf(places[i].sec, places[i].node.row) + tile / 2f).toPx())
                        val fi = orbFrom[0]; val ti = orbTo[0]
                        val ca = centre(fi); val cb = centre(ti)
                        val route = androidx.compose.ui.graphics.Path()
                        val fwd = edges.any { it.first == fi && it.second == ti }; val back = edges.any { it.first == ti && it.second == fi }
                        if (!orbStart[0].isNaN()) {
                            val st = androidx.compose.ui.geometry.Offset(orbStart[0], orbStart[1]); val dx = (cb.x - st.x) / 2f
                            route.moveTo(st.x, st.y); route.cubicTo(st.x + dx, st.y, cb.x - dx, cb.y, cb.x, cb.y)
                        } else if ((arcs[fi to ti] ?: arcs[ti to fi]) != null) {
                            // the ball takes the same way round as the line: out of the cover's top or bottom and back in
                            val side = arcs[fi to ti] ?: arcs.getValue(ti to fi)
                            val edge = (tile * (side * 0.5f)).toPx()
                            route.moveTo(ca.x, ca.y); route.lineTo(ca.x, ca.y + edge)
                            route.arcTo(ca.x, ca.y + edge, cb.x, cb.y + edge, side * (tile * ARC_LIFT).toPx(), (tile * ARC_CORNER).toPx())
                            route.lineTo(cb.x, cb.y)
                        } else if (fwd || back) {
                            val lo = if (fwd) fi else ti; val hi = if (fwd) ti else fi
                            val x0 = (xOf(places[lo].node.col) + tile).toPx(); val y0 = centre(lo).y; val x2 = xOf(places[hi].node.col).toPx(); val y2 = centre(hi).y
                            val dx = (x2 - x0) * 0.5f
                            if (fwd) { route.moveTo(ca.x, ca.y); route.lineTo(x0, y0); if (y0 == y2) route.lineTo(x2, y2) else route.cubicTo(x0 + dx, y0, x2 - dx, y2, x2, y2); route.lineTo(cb.x, cb.y) }
                            else { route.moveTo(ca.x, ca.y); route.lineTo(x2, y2); if (y0 == y2) route.lineTo(x0, y0) else route.cubicTo(x2 - dx, y2, x0 + dx, y0, x0, y0); route.lineTo(cb.x, cb.y) }
                        } else {
                            val dy = (cb.y - ca.y) / 2f; val dx = (cb.x - ca.x) / 2f
                            route.moveTo(ca.x, ca.y)
                            if (kotlin.math.abs(cb.y - ca.y) > kotlin.math.abs(cb.x - ca.x)) route.cubicTo(ca.x, ca.y + dy, cb.x, cb.y - dy, cb.x, cb.y) else route.cubicTo(ca.x + dx, ca.y, cb.x - dx, cb.y, cb.x, cb.y)
                        }
                        val pm = androidx.compose.ui.graphics.PathMeasure().apply { setPath(route, false) }
                        val glow = lineColors.getOrNull(fi)?.second ?: Color.White; val glowTo = lineColors.getOrNull(ti)?.first ?: Color.White
                        val col = androidx.compose.ui.graphics.lerp(glow, glowTo, t)
                        val vis = minOf(1f, t * 8f, (1f - t) * 8f)
                        // a short fading trail, then the ball: a soft coloured glow round a white-hot core
                        for (k in 7 downTo 0) {
                            val tt = (t - k * 0.025f).coerceAtLeast(0f)
                            val pos = pm.getPosition(pm.length * tt)
                            val fade = (1f - k / 8f) * vis
                            if (k == 0) { orbLast[0] = pos.x; orbLast[1] = pos.y }
                            if (k > 0) {
                                val r = 26.dp.toPx() * (1f - k * 0.06f)
                                drawCircle(androidx.compose.ui.graphics.Brush.radialGradient(listOf(col.copy(alpha = 0.8f * fade), col.copy(alpha = 0.25f * fade), Color.Transparent), pos, r), r, pos)
                            } else {
                                // the ball is one gradient, white-hot in the middle and melting into the glow: no rim anywhere
                                val r = 44.dp.toPx()
                                drawCircle(androidx.compose.ui.graphics.Brush.radialGradient(
                                    0f to Color.White.copy(alpha = vis), 0.09f to Color.White.copy(alpha = vis),
                                    0.19f to androidx.compose.ui.graphics.lerp(col, Color.White, 0.55f).copy(alpha = 0.97f * vis),
                                    0.32f to col.copy(alpha = 0.78f * vis), 0.5f to col.copy(alpha = 0.38f * vis),
                                    0.72f to col.copy(alpha = 0.12f * vis), 1f to col.copy(alpha = 0f), center = pos, radius = r), r, pos)
                            }
                        }
                    } else { orbLast[0] = Float.NaN }
                }
                places.forEachIndexed { i, pl ->
                    val n = pl.node
                    val here = found[i]
                    val isSel = i == selected
                    val sc by androidx.compose.animation.core.animateFloatAsState(if (i == grown) 1.5f else 1f, androidx.compose.animation.core.tween(GROW_MS, easing = FLOAT_EASING), label = "grow")
                    // by finger: 0 a whole column from the middle, 1 in the middle; size, glow and art all follow this one number
                    val closeness = remember(byFinger, tilePx, i) { androidx.compose.runtime.derivedStateOf { if (!byFinger) 0f else (1f - kotlin.math.abs(scroll.value - stopOf(i)) / (tilePx * COL_STEP)).coerceIn(0f, 1f) } }
                    Box(Modifier.offset(xOf(n.col), yOf(pl.sec, n.row)).size(tile).zIndex(if (isSel) 5f else 0f).graphicsLayer {
                        val s = if (byFinger && found[i].isNotEmpty()) 1f + 0.5f * closeness.value else sc
                        scaleX = s; scaleY = s
                    }) {
                        if (here.isEmpty()) {
                            val shape = RoundedCornerShape(COVER_RADIUS)
                            Box(Modifier.fillMaxSize().clip(shape).background(Color(0xFF15151A)).border(androidx.compose.foundation.BorderStroke(1.dp, Color(0xFF2A2A31)), shape))
                        } else {
                            var shown by remember(here) { mutableStateOf(here.indexOfFirst { it.id == lastTimelineGame }.coerceAtLeast(0)) }
                            val g = here[shown]
                            fun artOf(x: ShelfGame) = shelfArt.cover(x)
                            // The focused game glows like magical healing energy: a steady soft glow, with small flecks of colour drifting up through it
                            val art = remember(g.id, tick) { artOf(g) }
                            // The highlighted game counts as selected (its colours are the coverglow) before it has taken the focus.
                            if (isSel) LaunchedEffect(g.id) { onFocused(g) }
                            // The halo (glow and rays) comes and goes with the tile's growing and shrinking: from nothing to full over the same time.
                            val halo by androidx.compose.animation.core.animateFloatAsState(if (isSel && i == grown) 1f else 0f, androidx.compose.animation.core.tween(GROW_MS, easing = FLOAT_EASING), label = "halo")
                            val haloColors = remember(art) { edgeColors(art) }
                            val glow = if (byFinger) closeness.value else halo
                            if (glow > 0.01f) HealingGlow(glow, haloColors)
                            // A stack: the next game peeks out behind the front one, two dots show which of them is in front; up / down flips. The flip is a slide: the old front card
                            // slides out to the side and tucks in behind while the one that was behind slides forward to the top.
                            val slide = remember(here) { androidx.compose.animation.core.Animatable(1f) }
                            var prevIdx by remember(here) { mutableStateOf(-1) }
                            val flipScope = rememberCoroutineScope()
                            if (here.size > 1) {
                                val back = here[(shown + 1) % here.size]
                                val backArt = remember(back.id, tick) { artOf(back) }
                                if (backArt != null && slide.value >= 1f) Image(backArt, null, Modifier.fillMaxSize().offset(10.dp, (-10).dp).clip(RoundedCornerShape(COVER_RADIUS)).graphicsLayer { alpha = 0.55f }, contentScale = ContentScale.Fit)
                                val old = here.getOrNull(prevIdx)
                                val oldArt = remember(old?.id, tick) { old?.let { artOf(it) } }
                                if (oldArt != null && slide.value < 1f) {
                                    val p = slide.value
                                    Image(oldArt, null, Modifier.fillMaxSize().zIndex(if (p < 0.5f) 2f else 0f).graphicsLayer {
                                        val bulge = kotlin.math.sin(kotlin.math.PI * p).toFloat()
                                        translationX = (10.dp.toPx() * p) - 44.dp.toPx() * bulge
                                        translationY = -10.dp.toPx() * p
                                        alpha = 1f - 0.45f * p
                                    }.clip(RoundedCornerShape(COVER_RADIUS)), contentScale = ContentScale.Fit)
                                }
                            }
                            fun cycle(down: Boolean) {
                                // Up / down only cycle the game's versions, round and round: a stack never hands the selection to another timeline
                                prevIdx = shown
                                shown = (shown + (if (down) 1 else -1) + here.size) % here.size
                                lastTimelineGame = here[shown].id; onFocused(here[shown])
                                flipScope.launch { slide.snapTo(0f); slide.animateTo(1f, androidx.compose.animation.core.tween(300, easing = FLOAT_EASING)) }
                            }
                            if (here.size > 1) SideEffect { flips[i] = ::cycle }
                            val flip = Modifier.onPreviewKeyEvent { e ->
                                if (here.size > 1 && (e.key == Key.DirectionUp || e.key == Key.DirectionDown)) {
                                    if (e.type == KeyEventType.KeyDown) cycle(e.key == Key.DirectionDown)
                                    true
                                } else false
                            }
                            // by finger, a swipe up or down on a stack flips it (the strip keeps the sideways drags)
                            val swipe = if (here.size > 1) Modifier.pointerInput(here) {
                                var far = 0f
                                detectVerticalDragGestures(onDragStart = { far = 0f }, onDragEnd = { if (kotlin.math.abs(far) > 24.dp.toPx()) cycle(far < 0f) }) { change, d -> change.consume(); far += d }
                            } else Modifier
                            val slideIn = if (here.size > 1) Modifier.zIndex(1f).graphicsLayer {
                                val q = 1f - slide.value
                                translationX = 10.dp.toPx() * q; translationY = -10.dp.toPx() * q
                                alpha = 0.55f + 0.45f * slide.value
                            } else Modifier
                            val layers = remember(g.id, tick) { shelfArt.depth(g) }      // the layered, zoomed covers
                            CoverTile(g, art, slideIn.then(swipe).then(flip).focusRequester(tileFocus.getOrPut(here[0].id) { FocusRequester() }), {
                                if (i == selected || i == wanted[0]) { wanted[0] = -1; selected = i; lastTimelineGame = g.id; onFocused(g) }
                                else { focusPlace(selected); wanted[0] = -1; recentre++ }
                            }, { wanted[0] = -1; selected = i; lastTimelineGame = g.id; if (overview) overview = false else onOpen(g) }, layers, tilt, focusBorder = false, big = i == grown, closeness = if (byFinger) ({ closeness.value }) else null)
                            if (here.size > 1) Column(Modifier.align(Alignment.CenterEnd).padding(end = 5.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                                here.indices.forEach { d -> Box(Modifier.size(7.dp).clip(androidx.compose.foundation.shape.CircleShape).background(if (d == shown) Color.White else Color.White.copy(alpha = 0.35f))) }
                            }
                        }
                    }
                }
            }
        }
        // A tap at the top or bottom edge goes to the neighbouring timeline (up / down does it on a controller).
        val hintSec = places[selected].sec
        for (down in listOf(false, true)) {
            if (activeSecs.size < 2) continue
            val t = activeSecs[(activeSecs.indexOf(hintSec) + (if (down) 1 else -1) + activeSecs.size) % activeSecs.size]
            Box(Modifier.align(if (down) Alignment.BottomCenter else Alignment.TopCenter)) {
                TimelineTapZone {
                    // A tap is a touch: the focus does not move by itself in touch mode, so the selection is set directly (like tapping a cover).
                    val cur = places[selected]
                    val to = places.indices.filter { places[it].sec == t && found[it].isNotEmpty() }
                        .minWithOrNull(compareBy({ kotlin.math.abs(places[it].node.col - cur.node.col) }, { places[it].node.col }))
                    if (to != null) { wanted[0] = -1; selected = to; lastTimelineGame = found[to][0].id; onFocused(found[to][0]) }
                }
            }
        }
    }
}

/** How far an arc runs beyond the covers it passes (more than a selected cover's growth), and how round its corners are, both in cover widths. */
private const val ARC_LIFT = 0.42f
private const val ARC_CORNER = 0.3f

/** From ([x0], [y0]) out by [lift] (negative = up), along, and back to ([x2], [y2]), with rounded corners. */
private fun androidx.compose.ui.graphics.Path.arcTo(x0: Float, y0: Float, x2: Float, y2: Float, lift: Float, corner: Float) {
    val y = y0 + lift
    val dx = if (x2 > x0) corner else -corner
    val dy = if (lift > 0f) corner else -corner
    val k = 0.45f      // control points of a near-circular quarter turn
    lineTo(x0, y - dy)
    cubicTo(x0, y - dy * k, x0 + dx * k, y, x0 + dx, y)
    lineTo(x2 - dx, y)
    cubicTo(x2 - dx * k, y, x2, y - dy * k, x2, y - dy)
    lineTo(x2, y2)
}

/** The unmarked spot at the top or bottom edge that a finger taps to go to the neighbouring timeline (nothing is drawn). */
@Composable
private fun TimelineTapZone(onTap: () -> Unit) {
    val tap = androidx.compose.runtime.rememberUpdatedState(onTap)
    Box(Modifier.pointerInput(Unit) { detectTapGestures { tap.value() } }.size(width = 88.dp, height = 64.dp))
}

const val DEPTH_BACK_SCALE = 1.50f     // the art layer is drawn this much larger than its tile (25 % spare edge on each side)
const val DEPTH_BACK_SHIFT = 0.15f     // how far the art layer slides at full tilt, as a fraction of the tile (must stay under the 25 % spare edge)


/** True in the Depth effect's "unselected" mode: the selected (focused) game shows its normal static card, the others float. */
val LocalDepthIdleOnly = androidx.compose.runtime.staticCompositionLocalOf { false }

/** The covers on screen by game id, filled by [CoverTile]: the START / RESUME buttons are placed over the opened one. */
val LocalTileCoords = androidx.compose.runtime.staticCompositionLocalOf<HashMap<Long, LayoutCoordinates>?> { null }

/** One cover (a square). Controller focus shows as the cover glow; A / tap opens the game's launch sheet. No art: the game's name on the tile. */
@Composable
fun CoverTile(g: ShelfGame, art: ImageBitmap?, modifier: Modifier, onFocused: () -> Unit, onOpen: () -> Unit, layers: Pair<ImageBitmap, ImageBitmap>? = null, tilt: State<androidx.compose.ui.geometry.Offset>? = null, focusBorder: Boolean = true, big: Boolean? = null, closeness: (() -> Float)? = null) {
    val src = remember { androidx.compose.foundation.interaction.MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    LaunchedEffect(focused) { if (focused) onFocused() }
    val shape = RoundedCornerShape(COVER_RADIUS)
    val tileCoords = LocalTileCoords.current
    Box(
        modifier.onGloballyPositioned { tileCoords?.put(g.id, it) }.fillMaxWidth().aspectRatio(1f).coverGlow(focused && focusBorder, radius = COVER_RADIUS).clip(shape).background(if (art == null && layers == null) Color(0xFF212121) else Color.Transparent)     // no dark plate under art: it showed as a line at the edge
            .onPreviewKeyEvent { e -> if (e.key == Key.ButtonA) { if (e.type == KeyEventType.KeyUp) onOpen(); true } else false }
            .clickable(interactionSource = src, indication = null, onClick = onOpen),
        contentAlignment = Alignment.Center,
    ) {
        if (layers != null && tilt != null) {
            // OFF mode: the selected game's art eases from the zoomed look to its flat card, at the same pace as the tile grows.
            val still = (big ?: focused) && LocalDepthIdleOnly.current
            val zoom by androidx.compose.animation.core.animateFloatAsState(if (still) 1f else DEPTH_BACK_SCALE, androidx.compose.animation.core.tween(GROW_MS, easing = FLOAT_EASING), label = "artZoom")
            // The art sits behind the screen (drawn 8% larger so its edge never shows) and slides against the tilt; the logo layer stays fixed on the tile.
            Image(layers.first, g.title, Modifier.fillMaxSize().graphicsLayer {
                val z = if (closeness != null) DEPTH_BACK_SCALE + (1f - DEPTH_BACK_SCALE) * closeness() else zoom
                scaleX = z; scaleY = z
                translationX = -tilt.value.x * size.width * DEPTH_BACK_SHIFT; translationY = -tilt.value.y * size.height * DEPTH_BACK_SHIFT
            }, contentScale = ContentScale.Fit)
            Image(layers.second, null, Modifier.fillMaxSize(), contentScale = ContentScale.Fit)
        } else
        if (art != null) Image(art, g.title, Modifier.fillMaxSize(), contentScale = ContentScale.Fit)
        else Text(g.title, Modifier.padding(6.dp), style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurface, textAlign = TextAlign.Center, maxLines = 6)
    }
}

