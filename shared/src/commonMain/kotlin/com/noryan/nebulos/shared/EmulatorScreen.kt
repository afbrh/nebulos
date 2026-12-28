package com.noryan.nebulos.shared

import kotlin.time.TimeSource
import kotlin.math.roundToInt
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.gestures.waitForUpOrCancellation
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.focusRequester
import androidx.compose.foundation.focusable
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.FilterQuality
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.input.key.*
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.layout.onSizeChanged
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.unit.IntOffset
import androidx.compose.ui.unit.IntSize
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.noryan.nebulos.ui.components.FocusLine

/** A small tap of haptic feedback, like a keyboard key, played when an on-screen button goes down and again when it is released. The platform provides it (iOS); it does nothing elsewhere. */
val LocalPadHaptic = androidx.compose.runtime.staticCompositionLocalOf<() -> Unit> { {} }

/** Buttons of a Game Boy / Game Boy Advance, as the bits [EmuSession.runFrame] takes. */
object GbKey { const val A = 1; const val B = 2; const val SELECT = 4; const val START = 8; const val RIGHT = 16; const val LEFT = 32; const val UP = 64; const val DOWN = 128; const val R = 256; const val L = 512; const val X = 1024; const val Y = 2048 }

/** One running Game Boy / Game Boy Color / Game Boy Advance game. The platform makes it (iOS: mGBA through Kotlin/Native). */
interface EmuSession {
    val width: Int
    val height: Int
    val isGba: Boolean
    /** A console game (SNES): the picture fills a 4:3 area, smooth, no LCD grid, X / Y buttons on the touch pad. Handhelds stay whole-number scaled with the grid. */
    val console: Boolean get() = false
    /** A pad with X, Y, L and R (SNES). False for a two-button pad (NES). */
    val bigPad: Boolean get() = true
    /** Two screens stacked (DS): the picture is drawn whole at its own aspect, and a finger on the lower half is the stylus. */
    val dual: Boolean get() = false
    /** The stylus: [x], [y] in the lower screen's own pixels, or released. */
    fun touch(x: Int, y: Int, down: Boolean) {}
    /** DS: a game played with the stylus (Phantom Hourglass): no L / R on the screen. */
    val stylusOnly: Boolean get() = false
    /** DS: the picture's pixels for each of the DS's (more than 1: the 3D is drawn sharper). */
    val pixelScale: Int get() = 1
    /** An analog stick (the circle pad's job): the touch pad shows a stick in place of the cross. [x], [y] in -1..1, y down, 0 at rest. */
    val analog: Boolean get() = false
    fun stick(x: Float, y: Float) {}
    /** Blow into the microphone while held (DS). */
    fun mic(on: Boolean) {}
    /** DS: folded shut while on. */
    fun lid(closed: Boolean) {}
    /** Frames a second. */
    val fps: Double get() = 59.7275
    /** Presses [keys] and runs one frame; sound is sent to the speakers by the session itself. */
    fun runFrame(keys: Int)
    /** The picture of the last frame. */
    fun frame(): ImageBitmap
    fun saveState(): Boolean
    fun loadState(): Boolean
    /** Stops the game and writes the battery save. */
    fun close()
}

/** The height (screen pixels) of a 4:3 TV picture played by finger, sideways: the Switch games' picture is 1920 x 1080 at the top, so theirs ends at the same line. */
internal const val TV_TOUCH_HEIGHT = 1080f
/** Draws a TV picture with crisp pixels at a scale that is not a whole number (the iOS app sets it; null smooths the whole picture). */
internal var sharpScaler: (DrawScope.(ImageBitmap, Int, Int, Int, Int) -> Unit)? = null

/** The closed Duo held sideways: the strip at the right (screen pixels) that holds the camera hole, and the height its screen does not exceed. */
internal const val CAMERA_CLEAR = 209f
internal const val COVER_SCREEN_HEIGHT = 1500f

/** Game Boy sideways: the picture's whole-number scale, by finger and with a controller (the user's choice). */
private const val GB_LAND_SCALE = 8
private const val GB_LAND_SCALE_PAD = 9
private const val GBA_LAND_SCALE = 6
private const val GBA_LAND_SCALE_PAD = 7

/** Game Boy sideways: the largest cross and A / B buttons (dp). */
private const val GB_SIDE_CROSS = 104
private const val GB_SIDE_AB = 50
// under a 4:3 picture (NES, Super Nintendo): the cross, A / B, and each of the four Super Nintendo face buttons
private const val TV_CROSS = 92
private const val TV_AB = 46
private const val TV_FOUR = 35

/** DS sideways on the closed Duo: the top screen at a whole-number scale, and the touch screen in the height left under it. */
private const val DS_BOTH_TOP = 5

/** The camera hole's centre on the closed Duo held sideways, dp from the screen's right and bottom edges (from the simulator: check on the phone). */

/** Side of the cross / A-B clusters on the Game Boy portrait layout (dp). */
private const val GB_PAD_BOX = 150

/** Space above the Game Boy picture (dp): just under the camera hole (a guess, the simulator does not draw it: adjust on the phone). */
private const val GB_TOP_MARGIN = 200f / 3f   // = 200 px on the Duo's 3x screen (the user moved it 32 px lower than 168)

/** The user's rule (2026-12-20): handhelds play at their own size, whole-number scaled, with the LCD pixel grid. */
@Composable
fun EmulatorScreen(
    session: EmuSession, onClose: () -> Unit,
    /** Buttons on the screen and the MENU label (iOS). Off when the host brings its own (Android: Nebulos's pad router and Back menu). */
    ownControls: Boolean = true,
    /** A game controller is connected (iOS): the buttons on the screen are hidden, the picture stays where it is. */
    controller: Boolean = false,
    /** Buttons the host holds (Android: the controller, through the router). */
    externalKeys: () -> Int = { 0 },
    /** True while the host's own menu is open. */
    isPaused: () -> Boolean = { false },
    /** Called once, after the first picture has been drawn. */
    onFirstFrame: () -> Unit = {},
    /** RESUME: load the game's saved state as soon as the first picture is up. */
    autoResume: Boolean = false,
) {
    var frame by remember { mutableStateOf<ImageBitmap?>(null) }
    var drawn by remember { mutableStateOf(0) }       // counts pictures, so the canvas redraws when a session reuses one bitmap
    var menu by remember { mutableStateOf(false) }
    var note by remember { mutableStateOf("") }
    var swapped by remember { mutableStateOf(false) }      // DS: the touch screen is the large one
    var showFps by remember { mutableStateOf(false) }
    var fpsText by remember { mutableStateOf("") }
    val touch = remember { intArrayOf(0) }            // buttons held on the screen
    val pad = remember { intArrayOf(0) }              // buttons held on a keyboard / controller
    val focus = remember { FocusRequester() }
    val shown = remember { floatArrayOf(0f, 0f, 1f, 192f) }   // where the picture sits on screen (x, y, scale), for the stylus
    // Game Boy / Game Boy Color / Game Boy Advance with the app's own touch pad (iOS): the picture sits just below the top safe area (the Dynamic Island), the pad in the black space under it
    // (a NES cartridge, console without X / Y, takes the same layout as the Game Boy Advance, minus the shoulder buttons)
    val nes = session.console && !session.bigPad
    val snes = session.console && session.bigPad     // a Super Nintendo cartridge: the same layout as the Game Boy Advance, with the console picture and the four face buttons
    val fixedAspect = nes || snes      // console pictures: 5x across, 4x down (a TV showed them 4:3)
    var boxSize by remember { mutableStateOf(IntSize.Zero) }
    // (landscape, with a controller: no room is kept for the pad and the picture sits in the middle)
    val gbPortrait = ownControls && !session.dual && boxSize.width <= boxSize.height
    val spaced = session.isGba || nes || snes     // layouts whose controls follow the picture's own side margin
    val shoulders = session.isGba || snes          // L and R pills under the picture
    // Game Boy / Color (iOS): the screen lies sideways, the picture in the middle, the cross and SELECT to its left, A / B and START to its right
    val gbLand = ownControls && !session.dual && !session.console && !session.isGba && boxSize.width > boxSize.height
    val density = LocalDensity.current
    // The cover screen's Dynamic Island: iOS reports it only as a band on the right edge (no top inset). The status bar is hidden in a game, so the picture sits at the top
    // (a small margin for the rounded corners) and is centred.
    val topInsetPx = maxOf(WindowInsets.safeDrawing.getTop(density), with(density) { GB_TOP_MARGIN.dp.toPx() }.toInt())
    val bottomInsetPx = WindowInsets.safeDrawing.getBottom(density)
    val padHeightPx = with(density) { (GB_PAD_BOX + 32 + 8).dp.toPx() } + bottomInsetPx
    // The pad's places come from the Game Boy picture (160x144, the largest whole scale), whatever handheld is running: the cross, A and B sit at the same spots for Game Boy and Game Boy Advance.
    val refScale = if (boxSize.width > 0) maxOf(1, minOf(boxSize.width / 160, ((boxSize.height - topInsetPx - padHeightPx) / 144).toInt())) else 1
    val refMargin = (boxSize.width - 160 * refScale) / 2          // side margin of the Game Boy picture, px
    val refPadTop = topInsetPx + 144 * refScale + refMargin       // where the cross and A start: one margin under that picture, px
    // the Game Boy picture: whole-number scale, centred; (x, y, w, h) in pixels, or null before the first layout
    val gbRect: IntArray? = if (fixedAspect && gbPortrait && boxSize.width > 0) {
        // NES: the picture at a whole-number scale (5x on the Duo's cover screen: 1280 px of 1398), centred, at the same distance from the top
        // (a TV showed the 256 x 240 picture as 4:3, so its pixels were wider than tall: 5x across and 4x down gives exactly 4:3, 1280 x 960, still whole-number)
        val sc = maxOf(1, boxSize.width / session.width)
        val scY = maxOf(1, sc * 4 / 5)
        intArrayOf((boxSize.width - session.width * sc) / 2, topInsetPx, session.width * sc, session.height * scY)
    } else if (gbPortrait && boxSize.width > 0) {
        val sc = maxOf(1, minOf(boxSize.width / session.width, ((boxSize.height - topInsetPx - padHeightPx) / session.height).toInt()))
        intArrayOf((boxSize.width - session.width * sc) / 2, topInsetPx, session.width * sc, session.height * sc)
    } else null
    // the side margin the controls follow: the picture's own; the pills' distance from the bottom is half of pillMargin (the NES picture's 59 px is too tight there: it uses the Game Boy Advance's 99 px)
    val padMargin = if (gbRect != null) gbRect[0] else 0
    val pillMargin = if (nes || snes) 99 else padMargin
    // Game Boy Advance / NES: the controls (a 150 dp cluster each side) are centred between the L / R row (none on NES) and the SELECT / START row
    val padTopPx = if (gbRect != null && spaced) {
        val shouldersBottom = gbRect[1] + gbRect[3] + (if (shoulders) 49 + with(density) { 36.dp.roundToPx() } else 0)
        val pillsTop = boxSize.height - pillMargin / 2 - with(density) { 28.dp.roundToPx() }
        (shouldersBottom + pillsTop) / 2 - with(density) { GB_PAD_BOX.dp.roundToPx() } / 2
    } else refPadTop
    // Advance, sideways: the picture against the top edge too, 6x by finger, 7x with a controller
    val gbaLand = ownControls && !session.dual && session.isGba && boxSize.width > boxSize.height
    // NES and Super Nintendo, sideways, by finger: the Advance's buttons (NES without L and R; Super Nintendo with four face buttons)
    val tvLand = ownControls && (nes || snes) && boxSize.width > boxSize.height
    // DS, sideways on the closed Duo (iOS): the picture against the top, the stick and buttons in the bars beside it
    val dsLand = ownControls && session.dual && boxSize.width > boxSize.height && boxSize.height <= COVER_SCREEN_HEIGHT
    // (a button hidden under a finger never sees it lift)
    LaunchedEffect(controller) { if (controller) { touch[0] = 0; session.stick(0f, 0f); session.mic(false); if (session.dual) session.touch(0, 0, false) } }
    LaunchedEffect(Unit) { runCatching { focus.requestFocus() } }
    // 59.7275 frames a second, driven by the display's own frame clock
    LaunchedEffect(session) {
        val step = (1_000_000_000L / session.fps).toLong()
        var last = withFrameNanos { it }; var acc = 0.0
        var since = TimeSource.Monotonic.markNow(); var ran = 0; var shownFrames = 0; var gameNs = 0L; var copyNs = 0L; var worstNs = 0L; var missed = false
        while (true) {
            val now = withFrameNanos { it }
            if (!missed) worstNs = maxOf(worstNs, now - last)
            acc += (now - last).coerceAtMost(100_000_000L); last = now
            var n = 0
            if (menu || isPaused()) { acc = 0.0; since = TimeSource.Monotonic.markNow(); ran = 0; shownFrames = 0; gameNs = 0L; copyNs = 0L; worstNs = 0L; missed = true; continue }
            missed = false
            val t0 = TimeSource.Monotonic.markNow()
            while (acc >= step && n < 3) { session.runFrame(touch[0] or pad[0] or externalKeys()); acc -= step; n++ }
            if (n > 0) {
                val game = t0.elapsedNow(); val t1 = TimeSource.Monotonic.markNow()
                frame = session.frame(); drawn++; if (drawn == 1) onFirstFrame()
                ran += n; shownFrames++; gameNs += game.inWholeNanoseconds; copyNs += t1.elapsedNow().inWholeNanoseconds
            }
            // once a second: the game's speed against the console's, the pictures put on screen, and the time each one takes
            val span = since.elapsedNow().inWholeMilliseconds
            if (span >= 1000) {
                if (ran > 0) {
                    fun one(v: Double) = ((v * 10).roundToInt() / 10.0).toString()
                    fpsText = "game ${one(ran * 1000.0 / span)} / ${one(session.fps)}\nscreen ${one(shownFrames * 1000.0 / span)}\nrun ${one(gameNs / 1e6 / ran)} ms\ncopy ${one(copyNs / 1e6 / shownFrames)} ms\nworst ${one(worstNs / 1e6)} ms"
                    println("[fps] " + fpsText.replace("\n", ", "))
                }
                since = TimeSource.Monotonic.markNow(); ran = 0; shownFrames = 0; gameNs = 0L; copyNs = 0L; worstNs = 0L
            }
        }
    }
    DisposableEffect(session) { onDispose { session.close() } }
    LaunchedEffect(session) { if (autoResume) { while (drawn == 0) kotlinx.coroutines.delay(16); session.loadState() } }
    val statusBar = LocalStatusBar.current
    LaunchedEffect(menu) { statusBar(menu) }                 // (the iPhone shows its status bar while the game's menu is open)
    DisposableEffect(Unit) { onDispose { statusBar(false) } }
    Box(Modifier.fillMaxSize().onSizeChanged { boxSize = it }.background(Color.Black).then(if (session.dual) Modifier.pointerInput(session) {
        awaitEachGesture {
            val down = awaitFirstDown()          // (a finger on a button or the stick is theirs: they consume it)
            // (sideways there is bare screen beside the picture: a finger that lands there is not the stylus)
            val sx = (down.position.x - shown[0]) / shown[2]
            val sy = (down.position.y - shown[1]) / shown[2] + shown[3] - 192f
            if (dsLand && (sx < 0f || sx >= 256f || sy < 0f || sy >= 192f)) return@awaitEachGesture
            fun send(p: androidx.compose.ui.geometry.Offset, d: Boolean) {
                val px = ((p.x - shown[0]) / shown[2]).toInt(); val py = ((p.y - shown[1]) / shown[2] + shown[3]).toInt() - 192
                if (py >= 0) session.touch(px.coerceIn(0, 255), py.coerceIn(0, 191), d)
            }
            send(down.position, true)
            while (true) {
                val ev = awaitPointerEvent()
                val c = ev.changes.firstOrNull() ?: break
                if (!c.pressed) { session.touch(0, 0, false); break }
                send(c.position, true)
            }
        }
    } else Modifier).focusRequester(focus).focusable().onPreviewKeyEvent { e ->
        val bit = when (e.key) {
            Key.ButtonA -> GbKey.A; Key.ButtonB -> GbKey.B; Key.ButtonSelect -> GbKey.SELECT; Key.ButtonStart -> GbKey.START
            Key.DirectionRight -> GbKey.RIGHT; Key.DirectionLeft -> GbKey.LEFT; Key.DirectionUp -> GbKey.UP; Key.DirectionDown -> GbKey.DOWN
            Key.ButtonR1 -> GbKey.R; Key.ButtonL1 -> GbKey.L; Key.ButtonX -> GbKey.X; Key.ButtonY -> GbKey.Y
            Key.ButtonMode, Key.Escape -> { if (e.type == KeyEventType.KeyUp) menu = !menu; return@onPreviewKeyEvent true }
            else -> return@onPreviewKeyEvent false
        }
        if (menu) return@onPreviewKeyEvent false
        pad[0] = if (e.type == KeyEventType.KeyDown) pad[0] or bit else pad[0] and bit.inv()
        true
    }) {
        // the picture: the largest whole-number multiple that fits, centred, with the dark LCD grid over it
        Canvas(Modifier.fillMaxSize()) {
            val img = frame ?: return@Canvas
            drawn   // read: a new picture redraws
            if (dsLand) {
                // the top screen large at the top edge, the touch screen small under it
                val w = 256 * DS_BOTH_TOP; val h = 192 * DS_BOTH_TOP
                val bh = size.height.toInt() - h; val bw = bh * 4 / 3
                val bx = ((size.width - bw) / 2f).toInt()
                val tx = ((size.width - w) / 2f).toInt()
                // (swapped: the touch screen is the large one)
                if (swapped) { shown[0] = tx.toFloat(); shown[1] = 0f; shown[2] = DS_BOTH_TOP.toFloat() }
                else { shown[0] = bx.toFloat(); shown[1] = h.toFloat(); shown[2] = bh / 192f }
                shown[3] = 192f
                val ps = session.pixelScale
                val part = IntSize(256 * ps, 192 * ps)
                drawImage(img, IntOffset(0, if (swapped) 192 * ps else 0), part, IntOffset(tx, 0), IntSize(w, h), filterQuality = if (ps == 1) FilterQuality.None else FilterQuality.Low)
                drawImage(img, IntOffset(0, if (swapped) 0 else 192 * ps), part, IntOffset(bx, h), IntSize(bw, bh), filterQuality = if (ps == 1) FilterQuality.Low else FilterQuality.Medium)
                return@Canvas
            }
            if (session.dual) {
                // both screens stacked, as large as they fit
                val sc = minOf(size.width / img.width, size.height / img.height)
                val w = img.width * sc; val h = img.height * sc
                val x = ((size.width - w) / 2f).toInt(); val y = ((size.height - h) / 2f).toInt()
                shown[0] = x.toFloat(); shown[1] = y.toFloat(); shown[2] = sc * session.pixelScale; shown[3] = 0f
                drawImage(img, IntOffset.Zero, IntSize(img.width, img.height), IntOffset(x, y), IntSize(w.toInt(), h.toInt()), filterQuality = FilterQuality.Low)
                return@Canvas
            }
            if (session.console && !gbPortrait) {
                // a TV picture: 256x224 shown on the largest 4:3 area, as the console's pixels were not square
                var w = size.width; var h = w * 3f / 4f
                if (h > size.height) { h = size.height; w = h * 4f / 3f }
                // by finger (iOS): against the top, its bottom edge where the Switch games' picture ends; the buttons get the room below
                val byFinger = ownControls && !controller && size.width > size.height
                if (byFinger && h > TV_TOUCH_HEIGHT) { h = TV_TOUCH_HEIGHT; w = h * 4f / 3f }
                // with a controller, on the closed Duo (iOS): as large as it goes without reaching the camera in the lower right
                val byCamera = ownControls && controller && size.width > size.height && size.height <= COVER_SCREEN_HEIGHT
                // (it stays centred, so the same strip is left free on both sides)
                if (byCamera && w > size.width - CAMERA_CLEAR * 2) { w = size.width - CAMERA_CLEAR * 2; h = w * 3f / 4f }
                val x = ((size.width - w) / 2f).toInt(); val y = if (byFinger || byCamera) 0 else ((size.height - h) / 2f).toInt()
                val sharp = sharpScaler
                if (sharp != null) sharp(img, x, y, w.toInt(), h.toInt())
                else drawImage(img, IntOffset.Zero, IntSize(img.width, img.height), IntOffset(x, y), IntSize(w.toInt(), h.toInt()), filterQuality = FilterQuality.Low)
                return@Canvas
            }
            if (fixedAspect && gbRect != null) {
                drawImage(img, IntOffset.Zero, IntSize(img.width, img.height), IntOffset(gbRect[0], gbRect[1]), IntSize(gbRect[2], gbRect[3]), filterQuality = FilterQuality.None)
                return@Canvas
            }
            val availH = if (gbPortrait) size.height - topInsetPx - padHeightPx else size.height
            val availW = size.width
            // (sideways: 8x by finger, 9x with a controller, or the largest whole scale the screen holds; centred on the whole screen, against its top edge)
            val scale = if (gbaLand) maxOf(1, minOf(if (controller) GBA_LAND_SCALE_PAD else GBA_LAND_SCALE, (size.width / img.width).toInt(), (size.height / img.height).toInt()))
                else if (gbLand) maxOf(1, minOf(if (controller) GB_LAND_SCALE_PAD else GB_LAND_SCALE, (size.width / img.width).toInt(), (size.height / img.height).toInt()))
                else maxOf(1, minOf((availW / img.width).toInt(), (availH / img.height).toInt()))
            val w = img.width * scale; val h = img.height * scale
            val x = ((size.width - w) / 2f).toInt()
            val y = if (gbLand || gbaLand) 0 else if (gbPortrait) topInsetPx else ((size.height - h) / 2f).toInt()
            drawImage(img, IntOffset.Zero, IntSize(img.width, img.height), IntOffset(x, y), IntSize(w, h), filterQuality = FilterQuality.None)
            if (scale >= 3 && !session.console) {
                val gap = maxOf(1f, scale / 7f); val shade = Color.Black.copy(alpha = 84 / 255f)
                for (i in 0 until img.width) drawRect(shade, Offset(x + (i + 1) * scale - gap, y.toFloat()), Size(gap, h.toFloat()))
                for (j in 0 until img.height) drawRect(shade, Offset(x.toFloat(), y + (j + 1) * scale - gap), Size(w.toFloat(), gap))
            }
        }
        // SELECT and START as small pills at the bottom, centred, as far above the screen's bottom edge as the picture is from its side edges
        if (ownControls && !controller && gbRect != null) Row(Modifier.fillMaxWidth().offset { IntOffset(0, boxSize.height - (if (spaced) pillMargin / 2 else padMargin) - with(density) { 28.dp.roundToPx() }) }, horizontalArrangement = Arrangement.spacedBy(14.dp, Alignment.CenterHorizontally)) {
            PillBtn("SELECT", GbKey.SELECT, touch); PillBtn("START", GbKey.START, touch)
        }
        // Game Boy Advance: L and R under the picture (half a margin), moved in from its edges
        if (ownControls && !controller && gbRect != null && shoulders) {
            val top = gbRect[1] + gbRect[3] + 49
            val inset = 250      // px in from the picture's left / right edge (the pills sit between them, slightly centred)
            Box(Modifier.offset { IntOffset(gbRect[0] + inset, top) }) { PillBtn("L", GbKey.L, touch, 80, 36) }
            Box(Modifier.offset { IntOffset(gbRect[0] + gbRect[2] - inset - with(density) { 80.dp.roundToPx() }, top) }) { PillBtn("R", GbKey.R, touch, 80, 36) }
        }
        if ((gbLand || gbaLand) && !controller && boxSize.width > 0) {
            val sc = maxOf(1, minOf(if (gbaLand) GBA_LAND_SCALE else GB_LAND_SCALE, boxSize.width / session.width, boxSize.height / session.height))
            SidePad(touch, with(density) { ((boxSize.width - session.width * sc) / 2).toDp() }, with(density) { (boxSize.height - session.height * sc).toDp() },
                if (gbaLand) with(density) { (session.height * sc).toDp() } else null)
        }
        if (tvLand && !controller) {
            val h = minOf(TV_TOUCH_HEIGHT, boxSize.height.toFloat())
            SidePad(touch, with(density) { ((boxSize.width - h * 4f / 3f) / 2).toDp() }, with(density) { (boxSize.height - h).toDp() }, with(density) { h.toDp() }, shoulders = snes, four = snes, small = true)
        }
        if (dsLand) DsSidePad(touch, controller, session.stylusOnly, with(density) { boxSize.width.toDp() }, with(density) { boxSize.height.toDp() }, { on -> session.mic(on) }, { on -> session.lid(on) }, { x, y -> session.stick(x, y) }, { x, y, on -> session.touch(x, y, on) }) { swapped = !swapped; session.touch(0, 0, false) }
        if (ownControls && !gbLand && !gbaLand && !tvLand && !dsLand && (!controller || session.dual)) TouchPad(if (gbRect != null) (if (spaced) padMargin else refMargin) / density.density else 0f,   // (GBA: the controls sit as far in as its picture)
             if (gbRect != null) padTopPx / density.density else 0f, gbPortrait,
             session.isGba || (session.console && session.bigPad) || session.dual, (session.console && session.bigPad) || session.dual, touch, if (session.dual) ({ on: Boolean -> session.mic(on) }) else null, if (session.analog) ({ x: Float, y: Float -> session.stick(x, y) }) else null, micOnly = controller)
        GameMenu(menu, onDismiss = { menu = false }, options = listOf(GameMenuOption(if (showFps) "Hide FPS" else "Show FPS") { showFps = !showFps; menu = false }),
            onSave = { note = if (session.saveState()) "STATE SAVED" else "SAVING FAILED"; menu = false },
            onLoad = { note = if (session.loadState()) "STATE LOADED" else "NO STATE YET"; menu = false },
            onCloseGame = { onClose() })
        // the ring around the camera: a tap grows the menu out of it and pauses the game. It stays on top of the open menu, where a tap closes it again
        if (ownControls) CameraRing { menu = !menu }
        if (note.isNotEmpty() && !menu) {
            LaunchedEffect(note) { kotlinx.coroutines.delay(1500); note = "" }
            Text(note, Modifier.align(Alignment.TopCenter).windowInsetsPadding(WindowInsets.safeDrawing).padding(12.dp), style = MaterialTheme.typography.labelMedium, color = Color.White)
        }
    }
}

/** On-screen buttons for touch: a cross on the left, A / B on the right, Select / Start in the middle, and shoulder buttons for the Advance. */
@Composable
private fun TouchPad(sideMargin: Float, aTopDp: Float, compact: Boolean, shoulders: Boolean, console: Boolean, held: IntArray, mic: ((Boolean) -> Unit)? = null, stick: ((Float, Float) -> Unit)? = null, micOnly: Boolean = false) {
    val haptic = LocalPadHaptic.current
    @Composable
    fun Btn(label: String, bit: Int, mod: Modifier, size: Float = 56f) {
        var down by remember { mutableStateOf(false) }
        Box(mod.size(size.dp).clip(RoundedCornerShape(size.dp / 2)).background(if (down) Color(0x99FFFFFF) else Color(0x44FFFFFF))
            .pointerInput(bit) { awaitEachGesture { awaitFirstDown().consume(); down = true; held[0] = held[0] or bit; haptic(); waitForUpOrCancellation(); down = false; held[0] = held[0] and bit.inv(); haptic() } },
            contentAlignment = Alignment.Center) { Text(label, color = Color.White, fontSize = 14.sp) }
    }
    // with a controller, only the DS microphone stays: controllers have nothing to blow into
    if (micOnly) {
        if (mic != null) Box(Modifier.fillMaxSize().windowInsetsPadding(WindowInsets.safeDrawing).padding(16.dp), contentAlignment = Alignment.BottomCenter) { MicBtn(mic) }
        return
    }
    val box = if (compact) GB_PAD_BOX else if (console) 144 else 180   // the console pad has four face buttons, so its two clusters are smaller to fit a narrow screen
    val big = if (compact) 48f else if (console) 46f else 56f
    // (Game Boy portrait layout: the island sits at the top, so only the bottom inset applies to the pad)
    BoxWithConstraints(Modifier.fillMaxSize().windowInsetsPadding(if (compact) WindowInsets.safeDrawing.only(WindowInsetsSides.Bottom) else WindowInsets.safeDrawing).padding(16.dp)) {
        val maxH = maxHeight; val maxW = maxWidth
        if (stick != null) {
            // an analog stick: drag the knob; Link walks the way it points, slowly near the middle and running at the rim
            val r = 56f
            var knob by remember { mutableStateOf(androidx.compose.ui.geometry.Offset.Zero) }
            Box(Modifier.align(Alignment.BottomStart).size(box.dp).clip(RoundedCornerShape(box.dp / 2)).background(Color(0x33FFFFFF))
                .pointerInput(Unit) {
                    awaitEachGesture {
                        val down = awaitFirstDown(requireUnconsumed = false)
                        down.consume()
                        val c = androidx.compose.ui.geometry.Offset(size.width / 2f, size.height / 2f)
                        fun upd(p: androidx.compose.ui.geometry.Offset) {
                            var d = p - c
                            val rad = size.width / 2f
                            val len = kotlin.math.sqrt(d.x * d.x + d.y * d.y)
                            if (len > rad) d = androidx.compose.ui.geometry.Offset(d.x / len * rad, d.y / len * rad)
                            knob = d; stick(d.x / rad, d.y / rad)
                        }
                        upd(down.position)
                        while (true) {
                            val ev = awaitPointerEvent(); val ch = ev.changes.firstOrNull() ?: break
                            if (!ch.pressed) break
                            ch.consume()
                            upd(ch.position)
                        }
                        knob = androidx.compose.ui.geometry.Offset.Zero; stick(0f, 0f)
                    }
                }, contentAlignment = Alignment.Center) {
                Box(Modifier.offset { IntOffset(knob.x.toInt(), knob.y.toInt()) }.size(52.dp).clip(RoundedCornerShape(26.dp)).background(Color(0x88FFFFFF)))
            }
        } else
        // (Game Boy layout: the cross's left edge is the picture's side margin from the screen edge, and its top button that same margin under the picture)
        Box(Modifier.align(Alignment.BottomStart).then(if (compact) Modifier.offset((sideMargin - 16f).dp, (aTopDp - (16f + maxH.value - box)).dp) else Modifier).size(box.dp)) {
            DPad(box.dp, held)      // one cross piece: slide between directions, corners press two
        }
        // Super Nintendo: the four face buttons as a diamond that mirrors the cross (X on top, Y left, A right, B bottom), same size, spacing and height
        val diamond = compact && console
        Box(Modifier.align(Alignment.BottomEnd).then(if (diamond) Modifier.offset((-(sideMargin - 16f)).dp, (aTopDp - (16f + maxH.value - box)).dp) else Modifier).size(box.dp)) {
            if (diamond) {
                Btn("X", GbKey.X, Modifier.align(Alignment.TopCenter), big); Btn("Y", GbKey.Y, Modifier.align(Alignment.CenterStart), big)
                Btn("A", GbKey.A, Modifier.align(Alignment.CenterEnd), big); Btn("B", GbKey.B, Modifier.align(Alignment.BottomCenter), big)
            } else if (compact) {
                // A and B as on the original Game Boy: B to the left of A and a little lower (a 20 degree slant), buttons 15% larger twice.
                // A: its right edge is the picture's side margin from the screen edge. (Coordinates below are inside this 150 dp box, which ends 16 dp inside the screen's right and bottom edges.)
                val ab = big * 1.15f * 1.15f; val gap = 97f; val ang = 20f * kotlin.math.PI.toFloat() / 180f
                val ax = 16f + box - sideMargin - ab / 2
                // the pair's midpoint is level with the cross's centre (the cross's top is at aTopDp, so its centre is half a box lower)
                val ay = aTopDp + box / 2 - gap * kotlin.math.sin(ang) / 2 - (16f + maxH.value - box)
                val bx = ax - gap * kotlin.math.cos(ang); val by = ay + gap * kotlin.math.sin(ang)
                Btn("A", GbKey.A, Modifier.align(Alignment.TopStart).offset(x = (ax - ab / 2).dp, y = (ay - ab / 2).dp), ab)
                Btn("B", GbKey.B, Modifier.align(Alignment.TopStart).offset(x = (bx - ab / 2).dp, y = (by - ab / 2).dp), ab)
            } else { Btn("A", GbKey.A, Modifier.align(Alignment.CenterEnd), big); Btn("B", GbKey.B, Modifier.align(Alignment.BottomCenter), big) }
            if (console && !diamond) { Btn("X", GbKey.X, Modifier.align(Alignment.TopCenter), big); Btn("Y", GbKey.Y, Modifier.align(Alignment.CenterStart), big) }
        }
        if (!compact) Row(if (console) Modifier.align(Alignment.TopCenter).padding(top = 48.dp) else Modifier.align(Alignment.BottomCenter), horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            Btn("SEL", GbKey.SELECT, Modifier, 44f); Btn("STA", GbKey.START, Modifier, 44f)
            if (mic != null) MicBtn(mic)
        }
        if (shoulders && !compact) {
            Btn("L", GbKey.L, Modifier.align(Alignment.TopStart).padding(top = 48.dp)); Btn("R", GbKey.R, Modifier.align(Alignment.TopEnd).padding(top = 48.dp))
        }
    }
}

/** Game Boy on a sideways screen: controls in the black space around the picture ([bar] = the width beside it, [below] = the height under it). */
@Composable
private fun SidePad(held: IntArray, bar: androidx.compose.ui.unit.Dp, below: androidx.compose.ui.unit.Dp, advance: androidx.compose.ui.unit.Dp? = null, shoulders: Boolean = true, four: Boolean = false, small: Boolean = false) {
    val haptic = LocalPadHaptic.current
    @Composable
    fun Round(label: String, bit: Int, d: androidx.compose.ui.unit.Dp, mod: Modifier) {
        var down by remember { mutableStateOf(false) }
        Box(mod.size(d).clip(RoundedCornerShape(d / 2)).background(if (down) Color(0x99FFFFFF) else Color(0x44FFFFFF))
            .pointerInput(bit) { awaitEachGesture { awaitFirstDown().consume(); down = true; held[0] = held[0] or bit; haptic(); waitForUpOrCancellation(); down = false; held[0] = held[0] and bit.inv(); haptic() } },
            contentAlignment = Alignment.Center) { Text(label, color = Color.White, fontSize = 14.sp) }
    }
    // the black space beside and under the picture: the cross and A / B shrink to fit the side bars, SELECT / START sit in the middle of the strip below
    val cross = minOf(GB_SIDE_CROSS.dp, bar - 8.dp)
    val ab = minOf(GB_SIDE_AB.dp, (bar - 16.dp) / 2)
    val lift = cross * 0.37f      // (both sides sit above the middle: the cross centre where its up arrow would be)
    if (advance != null) {
        // Game Boy Advance ([advance] = the picture's height): L and R beside the picture, level with its bottom edge; the cross and A / B (Game Boy sizes) under it, SELECT / START just below it
        // ([small]: under a 4:3 picture the strip is short, so the cross and buttons shrink to leave a border)
        val c = (if (small) TV_CROSS else GB_SIDE_CROSS).dp; val d = (if (small) TV_AB else GB_SIDE_AB).dp
        val middle = advance + below / 2                  // the cross and A / B: half way from the picture to the bottom edge
        val gap = maxOf(4.dp, (bar - 72.dp) / 2)          // L and R's space from the picture; SELECT / START keep the same under it
        BoxWithConstraints(Modifier.fillMaxSize()) {
            val pills = (76 * 2 + 14).dp                  // SELECT and START together
            val side = (bar + (maxWidth - pills) / 2) / 2  // from a screen edge to half way between the picture's side and the nearer pill
            if (shoulders) Box(Modifier.align(Alignment.TopStart).offset(y = advance - 36.dp).width(bar), contentAlignment = Alignment.Center) { PillBtn("L", GbKey.L, held, 72, 36) }
            if (shoulders) Box(Modifier.align(Alignment.TopEnd).offset(y = advance - 36.dp).width(bar), contentAlignment = Alignment.Center) { PillBtn("R", GbKey.R, held, 72, 36) }
            DPad(c, held, Modifier.align(Alignment.TopStart).offset(x = side - c / 2, y = middle - c / 2))
            // Super Nintendo: the four face buttons as a diamond the size of the cross, in the place of A / B
            if (four) Box(Modifier.align(Alignment.TopEnd).offset(x = -(side - c / 2), y = middle - c / 2).size(c)) {
                val f = TV_FOUR.dp
                Round("X", GbKey.X, f, Modifier.align(Alignment.TopCenter)); Round("Y", GbKey.Y, f, Modifier.align(Alignment.CenterStart))
                Round("A", GbKey.A, f, Modifier.align(Alignment.CenterEnd)); Round("B", GbKey.B, f, Modifier.align(Alignment.BottomCenter))
            } else Box(Modifier.align(Alignment.TopEnd).offset(x = -(side - d - 2.dp), y = middle - (d + 34.dp) / 2).size(d * 2 + 4.dp, d + 34.dp)) {
                Round("B", GbKey.B, d, Modifier.align(Alignment.BottomStart)); Round("A", GbKey.A, d, Modifier.align(Alignment.TopEnd))
            }
            Row(Modifier.align(Alignment.TopCenter).offset(y = advance + gap), horizontalArrangement = Arrangement.spacedBy(14.dp)) {
                PillBtn("SELECT", GbKey.SELECT, held); PillBtn("START", GbKey.START, held)
            }
        }
        return
    }
    Box(Modifier.fillMaxSize()) {
        Box(Modifier.align(Alignment.CenterStart).width(bar).fillMaxHeight()) { DPad(cross, held, Modifier.align(Alignment.Center).offset(y = -lift)) }
        // A and B slanted as on the original Game Boy (B to the left of A and lower), against the right edge
        Box(Modifier.align(Alignment.CenterEnd).offset(y = -lift).padding(end = 6.dp).size(ab * 2 + 4.dp, ab + 34.dp)) {
            Round("B", GbKey.B, ab, Modifier.align(Alignment.BottomStart)); Round("A", GbKey.A, ab, Modifier.align(Alignment.TopEnd))
        }
        Row(Modifier.align(Alignment.BottomCenter).padding(bottom = maxOf(4.dp, (below - 28.dp) / 2)), horizontalArrangement = Arrangement.spacedBy(14.dp)) {
            PillBtn("SELECT", GbKey.SELECT, held); PillBtn("START", GbKey.START, held)
        }
    }
}

/** DS sideways, every key one size in the Switch games' shape: swap on the left, A B X Y down the right bar, Select, Start, Mic and Lid in a square right of the small screen, a stylus pad or the stick under the top screen's left edge, and unless [stylusOnly] L / R at the top of the bars. */
@Composable
private fun DsSidePad(held: IntArray, controller: Boolean, stylusOnly: Boolean, width: androidx.compose.ui.unit.Dp, height: androidx.compose.ui.unit.Dp, mic: (Boolean) -> Unit, lid: (Boolean) -> Unit, stick: (Float, Float) -> Unit, stylus: (Int, Int, Boolean) -> Unit, swap: () -> Unit) {
    val density = LocalDensity.current
    fun px(v: Int) = with(density) { v.toDp() }
    val picture = px(256 * DS_BOTH_TOP)
    val bottom = px(192 * DS_BOTH_TOP)
    val small = (height - bottom) * (4f / 3f)
    val bar = (width - picture) / 2
    val tw = 48.dp; val th = 40.dp; val gap = 8.dp
    val top = 100.dp; val step = th + 12.dp                     // the side columns
    val leftX = (bar - tw) / 2; val rightX = width - bar + (bar - tw) / 2
    val beside = (width + small) / 2 + gap * 2                  // the square right of the small screen
    val squareTop = bottom + (height - bottom - th * 2 - gap) / 2
    fun at(x: androidx.compose.ui.unit.Dp, y: androidx.compose.ui.unit.Dp) = Modifier.offset(x, y).size(tw, th)
    val bit = { b: Int -> { on: Boolean -> held[0] = if (on) held[0] or b else held[0] and b.inv() } }
    Box(Modifier.fillMaxSize()) {
        Key("MIC", at(beside, squareTop + th + gap), mic)
        Key("LID", at(beside + tw + gap, squareTop + th + gap), lid)          // (no controller button for it: it stays)
        Key("SWAP", at(leftX, top + step)) { if (it) swap() }
        if (controller) return@Box
        Key("SELECT", at(beside, squareTop), bit(GbKey.SELECT))
        Key("START", at(beside + tw + gap, squareTop), bit(GbKey.START))
        Key("A", at(rightX, top), bit(GbKey.A)); Key("B", at(rightX, top + step), bit(GbKey.B))
        Key("X", at(rightX, top + step * 2), bit(GbKey.X)); Key("Y", at(rightX, top + step * 3), bit(GbKey.Y))
        // Phantom Hourglass is played with the stylus: a pad standing for the DS's touch screen puts the fairy (and so Link) where the finger is.
        // Spirit Tracks has the stick. Both sit under the top screen's left edge.
        if (stylusOnly) StylusPad(stylus, Modifier.offset(bar - 72.dp, (bottom + height) / 2 - 54.dp).size(144.dp, 108.dp))
        else Stick(108.dp, stick, Modifier.offset(bar - 54.dp, (bottom + height) / 2 - 54.dp))
        if (!stylusOnly) {
            Key("L", at(leftX, top - step), bit(GbKey.L)); Key("R", at(rightX, top - step), bit(GbKey.R))
        }
    }
}

/** A small stand-in for the DS's touch screen (4:3): a finger anywhere on it is the stylus at the same place on the screen. */
@Composable
private fun StylusPad(stylus: (Int, Int, Boolean) -> Unit, mod: Modifier) {
    var at by remember { mutableStateOf<Offset?>(null) }
    val send by rememberUpdatedState(stylus)
    Box(mod.clip(RoundedCornerShape(10.dp)).background(Color(0x33FFFFFF))
        .pointerInput(Unit) {
            awaitEachGesture {
                val down = awaitFirstDown()
                fun put(p: Offset) {
                    val x = p.x.coerceIn(0f, size.width - 1f); val y = p.y.coerceIn(0f, size.height - 1f)
                    at = Offset(x, y)
                    send((x * 256 / size.width).toInt(), (y * 192 / size.height).toInt(), true)
                }
                down.consume(); put(down.position)
                while (true) {
                    val c = awaitPointerEvent().changes.firstOrNull { it.id == down.id } ?: break
                    c.consume()
                    if (!c.pressed) break
                    put(c.position)
                }
                at = null; send(0, 0, false)
            }
        }) {
        Canvas(Modifier.fillMaxSize()) { at?.let { drawCircle(Color(0x99FFFFFF), 9.dp.toPx(), it) } }
    }
}

/** A key in the Switch games' shape (a rounded rectangle); [press] gets true when the finger goes down and false when it lifts. */
@Composable
private fun Key(label: String, mod: Modifier, press: (Boolean) -> Unit) {
    val haptic = LocalPadHaptic.current
    val act by rememberUpdatedState(press)
    var down by remember { mutableStateOf(false) }
    Box(mod.clip(RoundedCornerShape(10.dp)).background(if (down) Color(0x99FFFFFF) else Color(0x44FFFFFF))
        .pointerInput(label) { awaitEachGesture { awaitFirstDown().consume(); down = true; act(true); haptic(); waitForUpOrCancellation(); down = false; act(false); haptic() } },
        contentAlignment = Alignment.Center) { Text(label, color = Color.White, fontSize = if (label.length > 1) 9.sp else 14.sp) }
}

@Composable
private fun MicBtn(f: (Boolean) -> Unit) {
    val haptic = LocalPadHaptic.current
    var down by remember { mutableStateOf(false) }
    Box(Modifier.size(44.dp).clip(RoundedCornerShape(22.dp)).background(if (down) Color(0x99FFFFFF) else Color(0x44FFFFFF))
        .pointerInput(Unit) { awaitEachGesture { awaitFirstDown().consume(); down = true; f(true); haptic(); waitForUpOrCancellation(); down = false; f(false); haptic() } },
        contentAlignment = Alignment.Center) { Text("MIC", color = Color.White, fontSize = 11.sp) }
}

/** An analog stick: drag the knob; Link walks the way it points, slowly near the middle and running at the rim. */
@Composable
private fun Stick(d: androidx.compose.ui.unit.Dp, stick: (Float, Float) -> Unit, mod: Modifier) {
    var knob by remember { mutableStateOf(Offset.Zero) }
    Box(mod.size(d).clip(RoundedCornerShape(d / 2)).background(Color(0x33FFFFFF))
        .pointerInput(Unit) {
            awaitEachGesture {
                val down = awaitFirstDown(requireUnconsumed = false)
                down.consume()
                val c = Offset(size.width / 2f, size.height / 2f)
                fun upd(p: Offset) {
                    var v = p - c
                    val rad = size.width / 2f
                    val len = kotlin.math.sqrt(v.x * v.x + v.y * v.y)
                    if (len > rad) v = Offset(v.x / len * rad, v.y / len * rad)
                    knob = v; stick(v.x / rad, v.y / rad)
                }
                upd(down.position)
                while (true) {
                    val ev = awaitPointerEvent(); val ch = ev.changes.firstOrNull() ?: break
                    if (!ch.pressed) break
                    ch.consume()
                    upd(ch.position)
                }
                knob = Offset.Zero; stick(0f, 0f)
            }
        }, contentAlignment = Alignment.Center) {
        Box(Modifier.offset { IntOffset(knob.x.toInt(), knob.y.toInt()) }.size(52.dp).clip(RoundedCornerShape(26.dp)).background(Color(0x88FFFFFF)))
    }
}

/** A small pill-shaped button (Game Boy portrait layout: SELECT, START). */
@Composable
private fun PillBtn(label: String, bit: Int, held: IntArray, width: Int = 76, height: Int = 28) {
    val haptic = LocalPadHaptic.current
    var down by remember { mutableStateOf(false) }
    Box(Modifier.size(width.dp, height.dp).clip(RoundedCornerShape(height.dp / 2)).background(if (down) Color(0x99FFFFFF) else Color(0x44FFFFFF))
        .pointerInput(bit) { awaitEachGesture { awaitFirstDown().consume(); down = true; held[0] = held[0] or bit; haptic(); waitForUpOrCancellation(); down = false; held[0] = held[0] and bit.inv(); haptic() } },
        contentAlignment = Alignment.Center) { Text(label, color = Color.White, fontSize = 10.sp) }
}
