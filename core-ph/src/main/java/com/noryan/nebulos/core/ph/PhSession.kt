package com.noryan.nebulos.core.ph

import android.app.Activity
import android.content.Context
import android.os.Handler
import android.os.Looper
import android.os.Process
import android.os.SystemClock
import com.noryan.nebulos.api.OptionCycleSupport
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.SecondToggleOptionSupport
import com.noryan.nebulos.api.ToggleOptionSupport
import com.noryan.nebulos.api.menu.CoreSessionBase
import com.noryan.nebulos.recomp.RecompInput
import com.noryan.recompsdl.RecompPad
import com.phrecomp.ph.PhInput
import java.io.File

/**
 * [com.noryan.nebulos.api.CoreSession] of the Phantom Hourglass core (own process). The game is held while the menu is open; save states are the port's
 * own, copied between its slot files and the shared Nebulos state folder.
 *
 * Controls: buttons go to the SDL virtual controller by position (A is A, B is B...); Start also taps the game's Menu button. The game moves Link with
 * the stylus, so the left stick AND the D-pad drive the port's analog stick (the D-pad's own shortcuts are the same as A/B/X/Y). L3 or R2 shows the other
 * screen, L2 or R3 blows into the microphone, holding Select closes the DS lid.
 */
class PhSession(private val activity: Activity, context: Context, romPath: String) :
    CoreSessionBase(context, "ph", romPath), OptionCycleSupport, ToggleOptionSupport, SecondToggleOptionSupport {
    private val main = Handler(Looper.getMainLooper())
    private val prefs = activity.getSharedPreferences("ph", Context.MODE_PRIVATE)
    private val stick = FloatArray(4)   // left stick up/down/left/right
    private val dpad = BooleanArray(4)  // D-pad up/down/left/right
    private var screen = SCREEN_TOUCH
    private var swapHeld = false
    private val data: File get() = PhFiles.dataDir(activity)

    /** Once the program's library is loaded: the choices kept from last time. */
    fun applySettings() = call {
        PhInput.nativeSetStickMode(true)
        PhInput.nativeShowScreen(screen)
        PhInput.nativeSetHdText(prefs.getBoolean(HD_TEXT, false))
        placeMap()
    }

    /** The corner map: the screen not shown, a quarter of the picture's size, bottom right (the game's Menu button is bottom left). */
    fun placeMap() = call {
        val view = activity.window.decorView
        val h = view.height
        val w = view.width
        if (!prefs.getBoolean(MAP, false) || screen == SCREEN_BOTH || h <= 0) PhInput.nativeSetMap(0, 0, 0, 0)
        else {
            val mh = h / 4
            val margin = h / 60
            val mw = mh * 4 / 3
            PhInput.nativeSetMap(w - mw - margin, h - mh - margin, mw, mh)
        }
    }

    private fun showScreen(value: Int) {
        screen = value
        call { PhInput.nativeShowScreen(value) }
        placeMap()
    }

    // ---- menu rows ----
    override val optionLabel = "Screen"
    override fun optionValue() = when (screen) { SCREEN_TOP -> "Top"; SCREEN_BOTH -> "Both"; else -> "Touch" }
    override fun cycleOption(): Boolean { showScreen((screen + 1) % 3); return true }
    override fun cycleOptionBack(): Boolean { showScreen((screen + 2) % 3); return true }

    override val toggleLabel = "Corner Map"
    override fun toggleValue() = prefs.getBoolean(MAP, false)
    override fun toggle(): Boolean { prefs.edit().putBoolean(MAP, !toggleValue()).apply(); placeMap(); return true }

    override val secondToggleLabel = "HD Text"
    override fun secondToggleValue() = prefs.getBoolean(HD_TEXT, false)
    override fun secondToggle(): Boolean {
        val on = !secondToggleValue()
        prefs.edit().putBoolean(HD_TEXT, on).apply()
        call { PhInput.nativeSetHdText(on) }
        return true
    }

    // ---- pause, states, close ----
    override fun pause() { releaseAll(); call { PhInput.nativeSetMenuPause(true) } }
    override fun resume() { call { PhInput.nativeSetMenuPause(false) } }

    /** The port's slots are 1..12; Nebulos' slot numbers fit inside them. */
    private fun nativeSlot(slot: Int) = slot.coerceIn(0, 11) + 1
    private fun portFile(slot: Int, ext: String) = File(data, "states/slot-%02d.%s".format(nativeSlot(slot), ext))

    override fun writeState(slot: Int, file: File): Boolean = try {
        PhInput.nativeClearStateResult()
        PhInput.nativeSaveState(nativeSlot(slot))
        if (!await()) false
        else {
            file.parentFile?.mkdirs()
            val part = File(file.path + ".part")
            portFile(slot, "state").copyTo(part, overwrite = true)
            val ok = part.renameTo(file)
            val png = portFile(slot, "png")
            if (ok && png.isFile) png.copyTo(thumbnailPath(slot), overwrite = true)
            ok
        }
    } catch (t: Throwable) {
        android.util.Log.e(TAG, "save state failed", t); false
    }

    override fun readState(slot: Int, file: File): Boolean = try {
        val target = portFile(slot, "state")
        target.parentFile?.mkdirs()
        file.copyTo(target, overwrite = true)
        PhInput.nativeClearStateResult()
        PhInput.nativeLoadState(nativeSlot(slot))
        await()
    } catch (t: Throwable) {
        android.util.Log.e(TAG, "load state failed", t); false
    }

    /** Called off the main thread: the state is taken at the game's next moment. */
    private fun await(): Boolean {
        val end = SystemClock.uptimeMillis() + STATE_TIMEOUT_MS
        while (SystemClock.uptimeMillis() < end) {
            val r = PhInput.nativeStateResult()
            if (r != 0) return r > 0
            Thread.sleep(30)
        }
        return false
    }

    override fun close() {
        releaseAll()
        call { PhInput.nativeSetMenuPause(true) }   // nothing is written by the game from here on
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 400)
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 700)
    }

    // ---- input ----
    fun releaseAll() {
        stick.fill(0f); dpad.fill(false); swapHeld = false
        call {
            RecompPad.nativeReleaseAll()
            PhInput.nativeSetStick(0f, 0f)
            PhInput.nativeSetMic(false)
            PhInput.nativeSetLid(false)
        }
    }

    override fun injectButton(pad: Pad, pressed: Boolean) = call {
        when (pad) {
            Pad.DPAD_UP, Pad.DPAD_DOWN, Pad.DPAD_LEFT, Pad.DPAD_RIGHT -> {
                dpad[pad.ordinal - Pad.DPAD_UP.ordinal] = pressed
                val x = (if (dpad[3]) 1f else 0f) - (if (dpad[2]) 1f else 0f)
                val y = (if (dpad[1]) 1f else 0f) - (if (dpad[0]) 1f else 0f)
                val scale = if (x != 0f && y != 0f) 0.7071f else 1f
                PhInput.nativeSetStick(x * scale, y * scale)
            }
            Pad.SELECT -> PhInput.nativeSetLid(pressed)
            Pad.L3 -> if (pressed) swap()
            else -> RecompInput.button(pad)?.let { RecompPad.nativeButton(it, pressed) }
        }
    }

    override fun injectAxis(pad: Pad, value: Float) = call {
        val v = value.coerceIn(0f, 1f)
        when (pad) {
            Pad.L2 -> PhInput.nativeSetMic(v > 0.5f)
            Pad.R2 -> {
                val held = v > 0.5f
                if (held && !swapHeld) swap()
                swapHeld = held
            }
            // SDL: +Y is down; canonical "up" is positive
            Pad.LS_UP, Pad.LS_DOWN -> { stick[if (pad == Pad.LS_UP) 0 else 1] = v; RecompPad.nativeAxis(RecompInput.AXIS_LEFTY, RecompInput.stick(stick[0], stick[1])) }
            Pad.LS_LEFT, Pad.LS_RIGHT -> { stick[if (pad == Pad.LS_LEFT) 2 else 3] = v; RecompPad.nativeAxis(RecompInput.AXIS_LEFTX, RecompInput.stick(stick[2], stick[3])) }
            else -> {}
        }
    }

    private fun swap() = showScreen(if (screen == SCREEN_TOP) SCREEN_TOUCH else SCREEN_TOP)

    private inline fun call(block: () -> Unit) {
        try { block() } catch (_: UnsatisfiedLinkError) { /* native library not loaded yet */ }
    }

    private companion object {
        const val TAG = "PhSession"
        const val SCREEN_TOUCH = 0; const val SCREEN_TOP = 1; const val SCREEN_BOTH = 2
        const val MAP = "corner_map"
        const val HD_TEXT = "hd_text"
        const val STATE_TIMEOUT_MS = 8000L
    }
}
