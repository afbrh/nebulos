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

    val controller = controllerConnected()
    LaunchedEffect(controller) { api.releaseAll() }   // (a touch button hidden under a finger never sees it lift)

    BoxWithConstraints(Modifier.fillMaxSize().background(Color.Black)) {
        // by finger, sideways: against the top, ending on the same line as the Switch games' picture; with a controller, as large as the screen allows
        val byFinger = !controller && maxWidth > maxHeight
        val tall = with(androidx.compose.ui.platform.LocalDensity.current) { TV_TOUCH_HEIGHT.toDp() }
        // with a controller, on the closed Duo: as large as it goes without reaching the camera in the lower right
        val density = androidx.compose.ui.platform.LocalDensity.current
        val byCamera = controller && maxWidth > maxHeight && with(density) { maxHeight.toPx() } <= COVER_SCREEN_HEIGHT
        val room = if (byCamera) maxWidth - with(density) { (CAMERA_CLEAR * 2).toDp() } else maxWidth      // (centred: the same strip free on both sides)
        val w = minOf(room, maxHeight * 4f / 3f, if (byFinger) tall * 4f / 3f else room)
        val place = if (byFinger || byCamera) Alignment.TopCenter else Alignment.Center
        UIKitView(
            factory = { container },
            modifier = Modifier.align(place).width(w).height(w * 3f / 4f),
            properties = UIKitInteropProperties(isInteractive = false, isNativeAccessibilityEnabled = false),
        )
        // camera, as in the Switch games: a finger dragged anywhere on the right side of the screen (not on a button) is the right stick
        if (state == 2) Box(Modifier.align(Alignment.TopEnd).fillMaxHeight().fillMaxWidth(0.55f).pointerInput(Unit) {
            awaitEachGesture {
                val down = awaitFirstDown(requireUnconsumed = true)
                val rad = 70.dp.toPx()
                val start = down.position
                while (true) {
                    val ev = awaitPointerEvent(); val ch = ev.changes.firstOrNull { it.id == down.id } ?: break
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
        if (state == 2 && !controller) ShipPad(api, w * 3f / 4f)      // (the controls go under the picture)
        GameMenu(menu, onDismiss = { menu = false }, options = emptyList(), onSave = null, onLoad = null, onCloseGame = onClose)
        CameraRing { menu = !menu }      // (on top: it stays while the menu is open)
    }
}

private const val MAX = 32767

/** On-screen N64 pad, all in the strip under the picture ([top] = the picture's height): Z, the stick, START, B and A, the four C buttons (buttons of the virtual pad,
 *  so the right stick stays free for the camera) and R. No L and no D-pad (the user's choice). The camera is a drag on the right side of the screen. */
@Composable
private fun ShipPad(api: ShipApi, top: androidx.compose.ui.unit.Dp) {
    @Composable
    fun Btn(label: String, mod: Modifier, size: Int, tint: Color = Color.White, press: (Boolean) -> Unit) {
        var down by remember { mutableStateOf(false) }
        Box(mod.size(size.dp).clip(RoundedCornerShape(size.dp / 2)).background(if (down) tint.copy(alpha = 0.6f) else tint.copy(alpha = 0.26f))
            .pointerInput(Unit) { awaitEachGesture { awaitFirstDown().consume(); down = true; press(true); waitForUpOrCancellation(); down = false; press(false) } },
            contentAlignment = Alignment.Center) { Text(label, color = Color.White, fontSize = if (size < 40) 11.sp else 14.sp) }
    }
    val yellow = Color(0xFFFFD84A); val green = Color(0xFF58D07A); val blue = Color(0xFF6FA8FF)
    @Composable
    fun Pill(label: String, mod: Modifier, width: Int, press: (Boolean) -> Unit) {
        var down by remember { mutableStateOf(false) }
        Box(mod.width(width.dp).height(36.dp).clip(RoundedCornerShape(18.dp)).background(Color.White.copy(alpha = if (down) 0.6f else 0.26f))
            .pointerInput(Unit) { awaitEachGesture { awaitFirstDown().consume(); down = true; press(true); waitForUpOrCancellation(); down = false; press(false) } },
            contentAlignment = Alignment.Center) { Text(label, color = Color.White, fontSize = 13.sp, maxLines = 1) }
    }
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val strip = maxHeight - top                       // the black strip under the picture
        val mid = top + strip / 2
        val half = maxWidth / 2
        fun at(x: androidx.compose.ui.unit.Dp, y: androidx.compose.ui.unit.Dp) = Modifier.align(Alignment.TopStart).offset(x, y)      // (x, y = top left corner)
        val stick = 92
        // Z and R where the Advance has L and R: beside the picture, their bottoms level with its bottom (the picture is 4:3 and centred)
        val bar = (maxWidth - top * 4f / 3f) / 2
        val gap = maxOf(4.dp, (bar - 72.dp) / 2)          // their space from the picture
        Pill("Z", at((bar - 72.dp) / 2, top - 36.dp), 72) { api.axis(4, if (it) MAX else -MAX - 1) }
        Pill("R", at(maxWidth - (bar + 72.dp) / 2, top - 36.dp), 72) { api.axis(5, if (it) MAX else -MAX - 1) }
        Pill("START", at(half - 38.dp, maxHeight - 44.dp), 76) { api.button(6, it) }
        // the stick: half way between the picture's side and START
        PadStick(at((bar + half - 38.dp) / 2 - (stick / 2).dp, mid - (stick / 2).dp), stick, api, 0, 1)
        // two offset rows of equal buttons, the lower one half a step to the right: B, C left, C up over A, C down, C right
        val x = half + 46.dp; val step = 52.dp; val shift = 26.dp
        val upper = mid - 45.dp; val lower = mid - 3.dp
        Btn("B", at(x, upper), 48, green) { api.button(1, it) }
        Btn("A", at(x + shift, lower), 48, blue) { api.button(0, it) }
        Btn("C<", at(x + step, upper), 48, yellow) { api.button(2, it) }
        Btn("Cv", at(x + step + shift, lower), 48, yellow) { api.button(3, it) }
        Btn("C^", at(x + step * 2, upper), 48, yellow) { api.button(4, it) }
        Btn("C>", at(x + step * 2 + shift, lower), 48, yellow) { api.button(8, it) }
    }
}

/** An analog stick on the touch pad: the knob follows the finger inside the ring; [ax] / [ay] are the SDL axes it drives. */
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
    }
}
