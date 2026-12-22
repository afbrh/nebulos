@file:OptIn(ExperimentalForeignApi::class)
package com.noryan.nebulos.shared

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
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.unit.IntOffset
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.viewinterop.UIKitInteropProperties
import androidx.compose.ui.viewinterop.UIKitView
import com.noryan.nebulos.ui.components.FocusLine
import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.cinterop.interpretCPointer
import kotlinx.cinterop.COpaque
import kotlinx.cinterop.COpaquePointer
import kotlinx.cinterop.objcPtr
import kotlinx.cinterop.toKString
import kotlinx.coroutines.delay
import nebulos.ship.nbsoh_start
import nebulos.ship.nbsoh_state
import nebulos.ship.nbsoh_progress
import nebulos.ship.nbsoh_text
import nebulos.ship.nbsoh_set_paused
import nebulos.ship.nbsoh_set_button
import nebulos.ship.nbsoh_set_axis
import nebulos.ship.nbsoh_release_all
import nebulos.ship.nbsoh_attach_view
import nebulos.twoship.nb2s_start
import nebulos.twoship.nb2s_state
import nebulos.twoship.nb2s_progress
import nebulos.twoship.nb2s_text
import nebulos.twoship.nb2s_set_paused
import nebulos.twoship.nb2s_set_button
import nebulos.twoship.nb2s_set_axis
import nebulos.twoship.nb2s_release_all
import nebulos.twoship.nb2s_attach_view
import platform.Foundation.NSBundle
import platform.Foundation.NSFileManager
import platform.UIKit.UIView
import platform.UIKit.UIColor

/**
 * Ocarina of Time through Ship of Harkinian (a native port, not an emulator). The game runs on its own thread inside the app and draws
 * into a UIKit view that this screen shows; the touch pad below feeds its SDL virtual pad. Personal build: the game files are made
 * from the player's own ROM on the first start.
 */
/** The same host API in each game's own library (the two ports each carry their own copy of the engine). */
interface ShipApi {
    val folder: String
    fun start(home: String, rom: String)
    fun state(): Int
    fun progress(): Float
    fun text(): String
    fun paused(on: Boolean)
    fun button(b: Int, down: Boolean)
    fun axis(a: Int, v: Int)
    fun releaseAll()
    fun attach(container: COpaquePointer?): Boolean
}

object OotApi : ShipApi {
    override val folder = "oot"
    override fun start(home: String, rom: String) = nbsoh_start(home, rom)
    override fun state() = nbsoh_state()
    override fun progress() = nbsoh_progress()
    override fun text() = nbsoh_text()?.toKString() ?: ""
    override fun paused(on: Boolean) = nbsoh_set_paused(if (on) 1 else 0)
    override fun button(b: Int, down: Boolean) = nbsoh_set_button(b, if (down) 1 else 0)
    override fun axis(a: Int, v: Int) = nbsoh_set_axis(a, v)
    override fun releaseAll() = nbsoh_release_all()
    override fun attach(container: COpaquePointer?) = nbsoh_attach_view(container) == 1
}

object MmApi : ShipApi {
    override val folder = "mm"
    override fun start(home: String, rom: String) = nb2s_start(home, rom)
    override fun state() = nb2s_state()
    override fun progress() = nb2s_progress()
    override fun text() = nb2s_text()?.toKString() ?: ""
    override fun paused(on: Boolean) = nb2s_set_paused(if (on) 1 else 0)
    override fun button(b: Int, down: Boolean) = nb2s_set_button(b, if (down) 1 else 0)
    override fun axis(a: Int, v: Int) = nb2s_set_axis(a, v)
    override fun releaseAll() = nb2s_release_all()
    override fun attach(container: COpaquePointer?) = nb2s_attach_view(container) == 1
}

object IosShip {
    /** The data folder: soh.o2r + assets come from the app bundle (ShipData), the game writes oot.o2r, Save and its config next to them. */
    fun prepare(api: ShipApi, home: String): String? {
        val fm = NSFileManager.defaultManager
        fm.createDirectoryAtPath(home, true, null, null)
        val bundled = (NSBundle.mainBundle.resourcePath ?: return "The app has no game helper files (ShipData).") + "/ShipData/${api.folder}"
        if (!fm.fileExistsAtPath("$bundled/assets")) return "The app has no game helper files (ShipData)."
        // always refresh the helper files: they belong to this build of the app
        for (name in (fm.contentsOfDirectoryAtPath(bundled, null) as? List<*> ?: emptyList<Any>()).mapNotNull { it as? String }.filter { !it.startsWith(".") }) {
            fm.removeItemAtPath("$home/$name", null)
            if (!fm.copyItemAtPath("$bundled/$name", "$home/$name", null)) return "Could not copy $name."
        }
        return null
    }
}

@Composable
fun ShipScreen(api: ShipApi, rom: String, home: String, onClose: () -> Unit) {
    var state by remember { mutableStateOf(1) }
    var progress by remember { mutableStateOf(0f) }
    var text by remember { mutableStateOf("") }
    var menu by remember { mutableStateOf(false) }
    var attached by remember { mutableStateOf(false) }
    val container = remember { UIView().also { it.backgroundColor = UIColor.blackColor } }

    LaunchedEffect(Unit) {
        api.start(home, rom)          // a no-op when the game already runs (it stays paused in the background between visits)
        api.paused(false)
        while (true) {
            state = api.state(); progress = api.progress(); text = api.text()
            if (state == 2 && !attached) attached = api.attach(interpretCPointer<COpaque>(container.objcPtr()))
            delay(100)
        }
    }
    DisposableEffect(Unit) { onDispose { api.releaseAll(); api.paused(true) } }
    LaunchedEffect(menu) { api.releaseAll(); api.paused(menu) }
    LaunchedEffect(state) { if (state == 3) { delay(5000); onClose() } }

    BoxWithConstraints(Modifier.fillMaxSize().background(Color.Black)) {
        val w = minOf(maxWidth, maxHeight * 4f / 3f)
        UIKitView(
            factory = { container },
            modifier = Modifier.align(Alignment.Center).width(w).height(w * 3f / 4f),
            properties = UIKitInteropProperties(isInteractive = false, isNativeAccessibilityEnabled = false),
        )
        // camera: a finger dragged over the picture is the right stick (free look); the farther from where it touched down, the faster
        if (state == 2) Box(Modifier.align(Alignment.Center).width(w).height(w * 3f / 4f).pointerInput(Unit) {
            awaitEachGesture {
                val down = awaitFirstDown(requireUnconsumed = true)
                val rad = 90.dp.toPx()
                val start = down.position
                while (true) {
                    val ev = awaitPointerEvent(); val ch = ev.changes.firstOrNull() ?: break
                    if (!ch.pressed) break
                    ch.consume()
                    val dx = ((ch.position.x - start.x) / rad).coerceIn(-1f, 1f); val dy = ((ch.position.y - start.y) / rad).coerceIn(-1f, 1f)
                    api.axis(2, (dx * MAX).toInt()); api.axis(3, (dy * MAX).toInt())
                }
                api.axis(2, 0); api.axis(3, 0)
            }
        })
        if (state != 2 || !attached) {
            Column(Modifier.align(Alignment.Center), horizontalAlignment = Alignment.CenterHorizontally) {
                Text(if (state == 3) text else if (state == 1 && text.isNotEmpty()) text else "STARTING THE GAME", color = Color.White, fontSize = 14.sp, modifier = Modifier.padding(horizontal = 24.dp))
                if (state == 1) Box(Modifier.padding(top = 12.dp).width(240.dp).height(6.dp).background(Color(0x33FFFFFF))) { Box(Modifier.fillMaxHeight().fillMaxWidth(progress.coerceIn(0f, 1f)).background(Color.White)) }
            }
        }
        if (state == 2) ShipPad(api)
        Text("MENU", Modifier.align(Alignment.TopStart).windowInsetsPadding(WindowInsets.safeDrawing).padding(10.dp).clip(RoundedCornerShape(8.dp))
            .pointerInput(Unit) { awaitEachGesture { awaitFirstDown().consume(); if (waitForUpOrCancellation() != null) menu = true } }.padding(horizontal = 10.dp, vertical = 6.dp),
            style = MaterialTheme.typography.labelSmall, color = Color(0xFF8A8A93))
        if (menu) Box(Modifier.fillMaxSize().background(Color(0xCC000000)), contentAlignment = Alignment.Center) {
            Column(Modifier.widthIn(max = 360.dp).fillMaxWidth().padding(24.dp)) {
                FocusLine("RESUME") { menu = false }
                FocusLine("CLOSE GAME") { onClose() }
            }
        }
    }
}

private const val MAX = 32767

/** On-screen N64 pad: stick left; A, B and the four C buttons right (buttons of the virtual pad, so the right stick stays free: a finger dragged over the picture is the camera); Z, L, R and Start. */
@Composable
private fun ShipPad(api: ShipApi) {
    @Composable
    fun Btn(label: String, mod: Modifier, size: Int, tint: Color = Color.White, press: (Boolean) -> Unit) {
        var down by remember { mutableStateOf(false) }
        Box(mod.size(size.dp).clip(RoundedCornerShape(size.dp / 2)).background(if (down) tint.copy(alpha = 0.6f) else tint.copy(alpha = 0.26f))
            .pointerInput(Unit) { awaitEachGesture { awaitFirstDown().consume(); down = true; press(true); waitForUpOrCancellation(); down = false; press(false) } },
            contentAlignment = Alignment.Center) { Text(label, color = Color.White, fontSize = if (size < 40) 11.sp else 14.sp) }
    }
    val yellow = Color(0xFFFFD84A); val green = Color(0xFF58D07A); val blue = Color(0xFF6FA8FF)
    Box(Modifier.fillMaxSize().windowInsetsPadding(WindowInsets.safeDrawing).padding(16.dp)) {
        // main stick (left) and camera stick (right): the pad's two sticks
        PadStick(Modifier.align(Alignment.BottomStart), 150, api, 0, 1)
        PadStick(Modifier.align(Alignment.BottomEnd), 110, api, 2, 3)
        // A and B
        Box(Modifier.align(Alignment.BottomCenter).padding(start = 40.dp).size(width = 150.dp, height = 110.dp)) {
            Btn("A", Modifier.align(Alignment.BottomEnd).padding(bottom = 20.dp), 64, blue) { api.button(0, it) }
            Btn("B", Modifier.align(Alignment.BottomStart).padding(bottom = 6.dp, start = 8.dp), 54, green) { api.button(1, it) }
        }
        // C buttons (the right stick of the pad): a diamond above A and B
        Box(Modifier.align(Alignment.BottomEnd).padding(bottom = 140.dp, end = 10.dp).size(130.dp)) {
            Btn("C^", Modifier.align(Alignment.TopCenter), 40, yellow) { api.button(4, it) }
            Btn("Cv", Modifier.align(Alignment.BottomCenter), 40, yellow) { api.button(3, it) }
            Btn("C<", Modifier.align(Alignment.CenterStart), 40, yellow) { api.button(2, it) }
            Btn("C>", Modifier.align(Alignment.CenterEnd), 40, yellow) { api.button(8, it) }
        }
        // D-pad (the games put four more items on it): above the main stick
        Box(Modifier.align(Alignment.BottomStart).padding(bottom = 170.dp, start = 24.dp).size(104.dp)) {
            Btn("^", Modifier.align(Alignment.TopCenter), 34) { api.button(11, it) }
            Btn("v", Modifier.align(Alignment.BottomCenter), 34) { api.button(12, it) }
            Btn("<", Modifier.align(Alignment.CenterStart), 34) { api.button(13, it) }
            Btn(">", Modifier.align(Alignment.CenterEnd), 34) { api.button(14, it) }
        }
        // shoulders: L and Z on the left, R on the right
        Row(Modifier.align(Alignment.TopStart).padding(top = 48.dp), horizontalArrangement = Arrangement.spacedBy(10.dp)) {
            Btn("L", Modifier, 48) { api.button(9, it) }
            Btn("Z", Modifier, 48) { api.axis(4, if (it) MAX else -MAX - 1) }
        }
        Btn("R", Modifier.align(Alignment.TopEnd).padding(top = 48.dp), 48) { api.axis(5, if (it) MAX else -MAX - 1) }
        var startDown by remember { mutableStateOf(false) }
        Box(Modifier.align(Alignment.TopCenter).padding(top = 52.dp).width(88.dp).height(40.dp).clip(RoundedCornerShape(20.dp)).background(Color.White.copy(alpha = if (startDown) 0.6f else 0.26f))
            .pointerInput(Unit) { awaitEachGesture { awaitFirstDown().consume(); startDown = true; api.button(6, true); waitForUpOrCancellation(); startDown = false; api.button(6, false) } },
            contentAlignment = Alignment.Center) { Text("START", color = Color.White, fontSize = 13.sp, maxLines = 1) }
    }
}

/** An analog stick on the touch pad: the knob follows the finger inside the ring; [ax] / [ay] are the SDL axes it drives (0/1 main stick, 2/3 camera). */
@Composable
private fun PadStick(mod: Modifier, sizeDp: Int, api: ShipApi, ax: Int, ay: Int) {
    var knob by remember { mutableStateOf(Offset.Zero) }
    Box(mod.size(sizeDp.dp).clip(RoundedCornerShape((sizeDp / 2).dp)).background(Color(0x33FFFFFF))
        .pointerInput(Unit) {
            awaitEachGesture {
                val down = awaitFirstDown(requireUnconsumed = false); down.consume()
                val c = Offset(size.width / 2f, size.height / 2f); val rad = size.width / 2f
                fun upd(p: Offset) {
                    var d = p - c
                    val len = kotlin.math.sqrt(d.x * d.x + d.y * d.y)
                    if (len > rad) d = Offset(d.x / len * rad, d.y / len * rad)
                    knob = d
                    api.axis(ax, (d.x / rad * MAX).toInt()); api.axis(ay, (d.y / rad * MAX).toInt())
                }
                upd(down.position)
                while (true) { val ev = awaitPointerEvent(); val ch = ev.changes.firstOrNull() ?: break; if (!ch.pressed) break; ch.consume(); upd(ch.position) }
                knob = Offset.Zero; api.axis(ax, 0); api.axis(ay, 0)
            }
        }, contentAlignment = Alignment.Center) {
        Box(Modifier.offset { IntOffset(knob.x.toInt(), knob.y.toInt()) }.size((sizeDp * 0.37f).dp).clip(RoundedCornerShape(sizeDp.dp)).background(Color(0x88FFFFFF)))
        if (ax == 2) Text("CAM", color = Color(0x66FFFFFF), fontSize = 10.sp, modifier = Modifier.align(Alignment.TopCenter).padding(top = 4.dp))
    }
}
