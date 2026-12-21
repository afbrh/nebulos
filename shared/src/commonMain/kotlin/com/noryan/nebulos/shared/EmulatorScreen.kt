package com.noryan.nebulos.shared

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
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.input.key.*
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.unit.IntOffset
import androidx.compose.ui.unit.IntSize
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.noryan.nebulos.ui.components.FocusLine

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
    /** DS: the corner map sits bottom right (Phantom Hourglass) or bottom left (Spirit Tracks: the game's Menu button is on the right). */
    val cornerRight: Boolean get() = false
    /** An analog stick (the circle pad's job): the touch pad shows a stick in place of the cross. [x], [y] in -1..1, y down, 0 at rest. */
    val analog: Boolean get() = false
    fun stick(x: Float, y: Float) {}
    /** Blow into the microphone while held (DS). */
    fun mic(on: Boolean) {}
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

/** The user's rule (2026-12-20): handhelds play at their own size, whole-number scaled, with the LCD pixel grid. */
@Composable
fun EmulatorScreen(
    session: EmuSession, onClose: () -> Unit,
    /** Buttons on the screen and the MENU label (iOS). Off when the host brings its own (Android: Nebulos's pad router and Back menu). */
    ownControls: Boolean = true,
    /** Buttons the host holds (Android: the controller, through the router). */
    externalKeys: () -> Int = { 0 },
    /** True while the host's own menu is open. */
    isPaused: () -> Boolean = { false },
    /** Called once, after the first picture has been drawn. */
    onFirstFrame: () -> Unit = {},
) {
    var frame by remember { mutableStateOf<ImageBitmap?>(null) }
    var drawn by remember { mutableStateOf(0) }       // counts pictures, so the canvas redraws when a session reuses one bitmap
    var menu by remember { mutableStateOf(false) }
    var screenMode by remember { mutableStateOf(0) }       // DS: 0 = the touch screen alone (the Nebulos view), 1 = the top screen, 2 = both
    var cornerMap by remember { mutableStateOf(false) }    // DS: the screen not shown, small in a corner
    var note by remember { mutableStateOf("") }
    val touch = remember { intArrayOf(0) }            // buttons held on the screen
    val pad = remember { intArrayOf(0) }              // buttons held on a keyboard / controller
    val focus = remember { FocusRequester() }
    val shown = remember { floatArrayOf(0f, 0f, 1f, 192f) }   // where the picture sits on screen (x, y, scale), for the stylus
    LaunchedEffect(Unit) { runCatching { focus.requestFocus() } }
    // 59.7275 frames a second, driven by the display's own frame clock
    LaunchedEffect(session) {
        val step = (1_000_000_000L / session.fps).toLong()
        var last = withFrameNanos { it }; var acc = 0.0
        while (true) {
            val now = withFrameNanos { it }
            acc += (now - last).coerceAtMost(100_000_000L); last = now
            var n = 0
            if (menu || isPaused()) { acc = 0.0; continue }
            while (acc >= step && n < 3) { session.runFrame(touch[0] or pad[0] or externalKeys()); acc -= step; n++ }
            if (n > 0) { frame = session.frame(); drawn++; if (drawn == 1) onFirstFrame() }
        }
    }
    DisposableEffect(session) { onDispose { session.close() } }
    Box(Modifier.fillMaxSize().background(Color.Black).then(if (session.dual) Modifier.pointerInput(session) {
        awaitEachGesture {
            val down = awaitFirstDown()          // (a finger on a button or the stick is theirs: they consume it)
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
            if (session.dual) {
                // the Nebulos view: the touch screen alone, as large as it fits (4:3); or the top screen; or both stacked. The other screen can sit in a corner.
                val src0 = if (screenMode == 0) 192 else 0
                val srcH = if (screenMode == 2) 384 else 192
                val sc = minOf(size.width / img.width, size.height / srcH)
                val w = img.width * sc; val h = srcH * sc
                val x = ((size.width - w) / 2f).toInt(); val y = ((size.height - h) / 2f).toInt()
                shown[0] = x.toFloat(); shown[1] = y.toFloat(); shown[2] = sc; shown[3] = src0.toFloat()
                drawImage(img, IntOffset(0, src0), IntSize(img.width, srcH), IntOffset(x, y), IntSize(w.toInt(), h.toInt()), filterQuality = FilterQuality.Low)
                if (cornerMap && screenMode != 2) {
                    val ow = (w / 4).toInt(); val oh = (192 * sc / 4).toInt()
                    val ox = if (session.cornerRight) x + w.toInt() - ow - 8 else x + 8
                    drawImage(img, IntOffset(0, if (screenMode == 0) 0 else 192), IntSize(img.width, 192), IntOffset(ox, y + h.toInt() - oh - 8), IntSize(ow, oh), filterQuality = FilterQuality.Low)
                }
                return@Canvas
            }
            if (session.console) {
                // a TV picture: 256x224 shown on the largest 4:3 area, as the console's pixels were not square
                var w = size.width; var h = w * 3f / 4f
                if (h > size.height) { h = size.height; w = h * 4f / 3f }
                val x = ((size.width - w) / 2f).toInt(); val y = ((size.height - h) / 2f).toInt()
                drawImage(img, IntOffset.Zero, IntSize(img.width, img.height), IntOffset(x, y), IntSize(w.toInt(), h.toInt()), filterQuality = FilterQuality.Low)
                return@Canvas
            }
            val scale = maxOf(1, minOf((size.width / img.width).toInt(), (size.height / img.height).toInt()))
            val w = img.width * scale; val h = img.height * scale
            val x = ((size.width - w) / 2f).toInt(); val y = ((size.height - h) / 2f).toInt()
            drawImage(img, IntOffset.Zero, IntSize(img.width, img.height), IntOffset(x, y), IntSize(w, h), filterQuality = FilterQuality.None)
            if (scale >= 3) {
                val gap = maxOf(1f, scale / 7f); val shade = Color.Black.copy(alpha = 84 / 255f)
                for (i in 0 until img.width) drawRect(shade, Offset(x + (i + 1) * scale - gap, y.toFloat()), Size(gap, h.toFloat()))
                for (j in 0 until img.height) drawRect(shade, Offset(x.toFloat(), y + (j + 1) * scale - gap), Size(w.toFloat(), gap))
            }
        }
        if (ownControls) TouchPad(session.isGba || (session.console && session.bigPad) || session.dual, (session.console && session.bigPad) || session.dual, touch, if (session.dual) ({ on: Boolean -> session.mic(on) }) else null, if (session.analog) ({ x: Float, y: Float -> session.stick(x, y) }) else null)
        if (ownControls) Text("MENU", Modifier.align(Alignment.TopStart).windowInsetsPadding(WindowInsets.safeDrawing).padding(10.dp).clip(RoundedCornerShape(8.dp))
            .pointerInput(Unit) { awaitEachGesture { awaitFirstDown().consume(); if (waitForUpOrCancellation() != null) menu = true } }.padding(horizontal = 10.dp, vertical = 6.dp),
            style = MaterialTheme.typography.labelSmall, color = Color(0xFF8A8A93))
        if (menu) Box(Modifier.fillMaxSize().background(Color(0xCC000000)), contentAlignment = Alignment.Center) {
            Column(Modifier.widthIn(max = 360.dp).fillMaxWidth().padding(24.dp)) {
                FocusLine("RESUME") { menu = false }
                if (session.dual) {
                    FocusLine("SCREEN: " + listOf("TOUCH", "TOP", "BOTH")[screenMode]) { screenMode = (screenMode + 1) % 3 }
                    FocusLine("CORNER MAP: " + if (cornerMap) "ON" else "OFF") { cornerMap = !cornerMap }
                }
                FocusLine("SAVE STATE") { note = if (session.saveState()) "STATE SAVED" else "SAVING FAILED"; menu = false }
                FocusLine("LOAD STATE") { note = if (session.loadState()) "STATE LOADED" else "NO STATE YET"; menu = false }
                FocusLine("CLOSE GAME") { onClose() }
            }
        }
        if (note.isNotEmpty() && !menu) {
            LaunchedEffect(note) { kotlinx.coroutines.delay(1500); note = "" }
            Text(note, Modifier.align(Alignment.TopCenter).windowInsetsPadding(WindowInsets.safeDrawing).padding(12.dp), style = MaterialTheme.typography.labelMedium, color = Color.White)
        }
    }
}

/** On-screen buttons for touch: a cross on the left, A / B on the right, Select / Start in the middle, and shoulder buttons for the Advance. */
@Composable
private fun TouchPad(shoulders: Boolean, console: Boolean, held: IntArray, mic: ((Boolean) -> Unit)? = null, stick: ((Float, Float) -> Unit)? = null) {
    @Composable
    fun Btn(label: String, bit: Int, mod: Modifier, size: Int = 56) {
        var down by remember { mutableStateOf(false) }
        Box(mod.size(size.dp).clip(RoundedCornerShape(size.dp / 2)).background(if (down) Color(0x99FFFFFF) else Color(0x44FFFFFF))
            .pointerInput(bit) { awaitEachGesture { awaitFirstDown().consume(); down = true; held[0] = held[0] or bit; waitForUpOrCancellation(); down = false; held[0] = held[0] and bit.inv() } },
            contentAlignment = Alignment.Center) { Text(label, color = Color.White, fontSize = 14.sp) }
    }
    @Composable
    fun MicBtn(f: (Boolean) -> Unit) {
        var down by remember { mutableStateOf(false) }
        Box(Modifier.size(44.dp).clip(RoundedCornerShape(22.dp)).background(if (down) Color(0x99FFFFFF) else Color(0x44FFFFFF))
            .pointerInput(Unit) { awaitEachGesture { awaitFirstDown().consume(); down = true; f(true); waitForUpOrCancellation(); down = false; f(false) } },
            contentAlignment = Alignment.Center) { Text("MIC", color = Color.White, fontSize = 11.sp) }
    }
    val box = if (console) 144 else 180   // the console pad has four face buttons, so its two clusters are smaller to fit a narrow screen
    val big = if (console) 46 else 56
    Box(Modifier.fillMaxSize().windowInsetsPadding(WindowInsets.safeDrawing).padding(16.dp)) {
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
        Box(Modifier.align(Alignment.BottomStart).size(box.dp)) {
            Btn("^", GbKey.UP, Modifier.align(Alignment.TopCenter), big); Btn("v", GbKey.DOWN, Modifier.align(Alignment.BottomCenter), big)
            Btn("<", GbKey.LEFT, Modifier.align(Alignment.CenterStart), big); Btn(">", GbKey.RIGHT, Modifier.align(Alignment.CenterEnd), big)
        }
        Box(Modifier.align(Alignment.BottomEnd).size(box.dp)) {
            Btn("A", GbKey.A, Modifier.align(Alignment.CenterEnd), big); Btn("B", GbKey.B, Modifier.align(Alignment.BottomCenter), big)
            if (console) { Btn("X", GbKey.X, Modifier.align(Alignment.TopCenter), big); Btn("Y", GbKey.Y, Modifier.align(Alignment.CenterStart), big) }
        }
        Row(if (console) Modifier.align(Alignment.TopCenter).padding(top = 48.dp) else Modifier.align(Alignment.BottomCenter), horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            Btn("SEL", GbKey.SELECT, Modifier, 44); Btn("STA", GbKey.START, Modifier, 44)
            if (mic != null) MicBtn(mic)
        }
        if (shoulders) {
            Btn("L", GbKey.L, Modifier.align(Alignment.TopStart).padding(top = 48.dp)); Btn("R", GbKey.R, Modifier.align(Alignment.TopEnd).padding(top = 48.dp))
        }
    }
}
