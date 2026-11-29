package com.noryan.nebulos.core.st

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
import com.strecomp.st.StInput
import java.io.File

/**
 * [com.noryan.nebulos.api.CoreSession] of the Spirit Tracks core (own process). The game is held while the menu is open; save states are the port's
 * own, copied between its slot files and the shared Nebulos state folder.
 *
 * Controls: buttons go to the SDL virtual controller by position (A is A, B is B...). The port has native button controls: the D-pad or the left
 * stick (analog) walks Link, A talks / picks up / rolls, B swings the sword, Select with a direction does the game's old D-pad actions, and Start
 * taps the game's Menu button. L3 or R2 shows the other screen; L2 or R3 blows into the microphone (the Spirit Flute). Fingers are the stylus.
 */
class StSession(private val activity: Activity, context: Context, romPath: String) :
    CoreSessionBase(context, "st", romPath), OptionCycleSupport, ToggleOptionSupport, SecondToggleOptionSupport {
    private val main = Handler(Looper.getMainLooper())
    private val prefs = activity.getSharedPreferences("st", Context.MODE_PRIVATE)
    private val stick = FloatArray(4)   // left stick up/down/left/right
    private val blow = BooleanArray(2)  // L2 / R3 held
    private var screen = SCREEN_TOUCH
    private var swapHeld = false
    private val data: File get() = StFiles.dataDir(activity)

    /** Once the program's library is loaded: the choices kept from last time. */
    fun applySettings() = call {
        StInput.nativeSetStickMode(true)
        StInput.nativeShowScreen(screen)
        StInput.nativeSetHdText(prefs.getBoolean(HD_TEXT, false))
        placeMap()
    }

    /** The corner map: the screen not shown, a quarter of the picture's size, bottom left (the game's Menu button is bottom right). */
    fun placeMap() = call {
        val view = activity.window.decorView
        val h = view.height
        val w = view.width
        if (!prefs.getBoolean(MAP, false) || screen == SCREEN_BOTH || h <= 0) StInput.nativeSetMap(0, 0, 0, 0)
        else {
            val mh = h / 4
            val margin = h / 60
            val mw = mh * 4 / 3
            StInput.nativeSetMap(margin, h - mh - margin, mw, mh)
        }
    }

    private fun showScreen(value: Int) {
        screen = value
        call { StInput.nativeShowScreen(value) }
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
        call { StInput.nativeSetHdText(on) }
        return true
    }

    // ---- pause, states, close ----
    override fun pause() { releaseAll(); call { StInput.nativeSetMenuPause(true) } }
    override fun resume() { call { StInput.nativeSetMenuPause(false) } }

    /** The port's slots are 1..12; Nebulos' slot numbers fit inside them. */
    private fun nativeSlot(slot: Int) = slot.coerceIn(0, 11) + 1
    private fun portFile(slot: Int, ext: String) = File(data, "states/slot-%02d.%s".format(nativeSlot(slot), ext))

    override fun writeState(slot: Int, file: File): Boolean = try {
        StInput.nativeClearStateResult()
        StInput.nativeSaveState(nativeSlot(slot))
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
        StInput.nativeClearStateResult()
        StInput.nativeLoadState(nativeSlot(slot))
        await()
    } catch (t: Throwable) {
        android.util.Log.e(TAG, "load state failed", t); false
    }

    /** Called off the main thread: the state is taken at the game's next moment. */
    private fun await(): Boolean {
        val end = SystemClock.uptimeMillis() + STATE_TIMEOUT_MS
        while (SystemClock.uptimeMillis() < end) {
            val r = StInput.nativeStateResult()
            if (r != 0) return r > 0
            Thread.sleep(30)
        }
        return false
    }

    override fun close() {
        releaseAll()
        call { StInput.nativeSetMenuPause(true) }   // nothing is written by the game from here on
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 400)
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 700)
    }

    // ---- input ----
    fun releaseAll() {
        stick.fill(0f); blow.fill(false); swapHeld = false
        call {
            RecompPad.nativeReleaseAll()
            StInput.nativeSetMicSample(false)
        }
    }

    override fun injectButton(pad: Pad, pressed: Boolean) = call {
        when (pad) {
            Pad.L3 -> if (pressed) swap()
            Pad.R3 -> blow(1, pressed)
            else -> RecompInput.button(pad)?.let { RecompPad.nativeButton(it, pressed) }
        }
    }

    override fun injectAxis(pad: Pad, value: Float) = call {
        val v = value.coerceIn(0f, 1f)
        when (pad) {
            Pad.L2 -> blow(0, v > 0.5f)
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

    /** The port's recorded breath, while either blow button is held. */
    private fun blow(button: Int, held: Boolean) {
        blow[button] = held
        StInput.nativeSetMicSample(blow[0] || blow[1])
    }

    private fun swap() = showScreen(if (screen == SCREEN_TOP) SCREEN_TOUCH else SCREEN_TOP)

    private inline fun call(block: () -> Unit) {
        try { block() } catch (_: UnsatisfiedLinkError) { /* native library not loaded yet */ }
    }

    private companion object {
        const val TAG = "StSession"
        const val SCREEN_TOUCH = 0; const val SCREEN_TOP = 1; const val SCREEN_BOTH = 2
        const val MAP = "corner_map"
        const val HD_TEXT = "hd_text"
        const val STATE_TIMEOUT_MS = 8000L
    }
}
