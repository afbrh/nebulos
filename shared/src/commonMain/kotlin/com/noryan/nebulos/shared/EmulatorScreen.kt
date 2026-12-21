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
    var note by remember { mutableStateOf("") }
    val touch = remember { intArrayOf(0) }            // buttons held on the screen
    val pad = remember { intArrayOf(0) }              // buttons held on a keyboard / controller
    val focus = remember { FocusRequester() }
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
    Box(Modifier.fillMaxSize().background(Color.Black).focusRequester(focus).focusable().onPreviewKeyEvent { e ->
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
        if (ownControls) TouchPad(session.isGba || (session.console && session.bigPad), session.console && session.bigPad, touch)
        if (ownControls) Text("MENU", Modifier.align(Alignment.TopStart).windowInsetsPadding(WindowInsets.safeDrawing).padding(10.dp).clip(RoundedCornerShape(8.dp))
            .pointerInput(Unit) { awaitEachGesture { awaitFirstDown(); if (waitForUpOrCancellation() != null) menu = true } }.padding(horizontal = 10.dp, vertical = 6.dp),
            style = MaterialTheme.typography.labelSmall, color = Color(0xFF8A8A93))
        if (menu) Box(Modifier.fillMaxSize().background(Color(0xCC000000)), contentAlignment = Alignment.Center) {
            Column(Modifier.widthIn(max = 360.dp).fillMaxWidth().padding(24.dp)) {
                FocusLine("RESUME") { menu = false }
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
private fun TouchPad(shoulders: Boolean, console: Boolean, held: IntArray) {
    @Composable
    fun Btn(label: String, bit: Int, mod: Modifier, size: Int = 56) {
        var down by remember { mutableStateOf(false) }
        Box(mod.size(size.dp).clip(RoundedCornerShape(size.dp / 2)).background(if (down) Color(0x99FFFFFF) else Color(0x44FFFFFF))
            .pointerInput(bit) { awaitEachGesture { awaitFirstDown(); down = true; held[0] = held[0] or bit; waitForUpOrCancellation(); down = false; held[0] = held[0] and bit.inv() } },
            contentAlignment = Alignment.Center) { Text(label, color = Color.White, fontSize = 14.sp) }
    }
    val box = if (console) 144 else 180   // the console pad has four face buttons, so its two clusters are smaller to fit a narrow screen
    val big = if (console) 46 else 56
    Box(Modifier.fillMaxSize().windowInsetsPadding(WindowInsets.safeDrawing).padding(16.dp)) {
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
        }
        if (shoulders) {
            Btn("L", GbKey.L, Modifier.align(Alignment.TopStart).padding(top = 48.dp)); Btn("R", GbKey.R, Modifier.align(Alignment.TopEnd).padding(top = 48.dp))
        }
    }
}
