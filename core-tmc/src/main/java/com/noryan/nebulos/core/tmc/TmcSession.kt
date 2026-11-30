package com.noryan.nebulos.core.tmc

import android.app.Activity
import android.content.Context
import android.os.Handler
import android.os.Looper
import android.os.Process
import android.os.SystemClock
import com.noryan.nebulos.api.OptionCycleSupport
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.menu.CoreSessionBase
import com.noryan.nebulos.recomp.RecompInput
import java.io.File

/**
 * [com.noryan.nebulos.api.CoreSession] of the Minish Cap core (own process). The game is held while the menu is open; save states are the engine's own,
 * written straight into the shared Nebulos state folder.
 *
 * Controls: the game's A and B are the buttons printed A and B, L1/R1 are L/R, Start and Select the game's; the left stick moves like the D-pad. Holding
 * R2 fast-forwards and L2 rewinds (both the engine's own).
 */
class TmcSession(private val activity: Activity, context: Context, romPath: String) :
    CoreSessionBase(context, "tmc", romPath), OptionCycleSupport {
    private val main = Handler(Looper.getMainLooper())
    private val prefs = activity.getSharedPreferences("tmc", Context.MODE_PRIVATE)
    private val stick = FloatArray(4)    // left stick up/down/left/right, as D-pad presses
    private val held = BooleanArray(4)   // the D-pad itself

    private val fourThree get() = prefs.getBoolean(FOUR_THREE, true)

    /** Once the game's library is loaded, and after a change in the menu. */
    fun applySettings() = call { TmcNative.nativeSetView(fourThree) }

    // ---- menu rows ----
    override val optionLabel = "View"
    override fun optionValue() = if (fourThree) "4:3" else "Original"
    override fun cycleOption(): Boolean { prefs.edit().putBoolean(FOUR_THREE, !fourThree).apply(); applySettings(); return true }
    override fun cycleOptionBack(): Boolean = cycleOption()

    // ---- pause, states, close ----
    override fun pause() { releaseAll(); call { TmcNative.nativeSetPaused(true) } }
    override fun resume() { call { TmcNative.nativeSetPaused(false) } }

    override fun writeState(slot: Int, file: File): Boolean {
        file.parentFile?.mkdirs()
        val part = File(file.path + ".part")
        part.delete()
        val ok = state(part, save = true) && part.isFile && part.renameTo(file)
        if (!ok) part.delete()
        return ok
    }

    override fun readState(slot: Int, file: File): Boolean = state(file, save = false)

    private fun state(file: File, save: Boolean): Boolean =
        try { TmcNative.nativeState(file.absolutePath, save) } catch (_: UnsatisfiedLinkError) { false }

    /** The game writes its save and ends, and its screen with it; the process is ended if that takes too long. */
    override fun close() {
        releaseAll()
        call { TmcNative.nativeQuit() }
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 2000)
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 2500)
    }

    // ---- input ----
    private val downAt = HashMap<Int, Long>()   // SDL button -> uptime of its last press
    private val tokens = HashMap<Int, Any>()    // SDL button -> its delayed release

    fun releaseAll() {
        stick.fill(0f)
        held.fill(false)
        tokens.values.forEach { main.removeCallbacksAndMessages(it) }
        call { TmcNative.nativeReleaseAll() }
    }

    /** The engine reads SDL's A as the Game Boy's A, whatever the position. */
    private fun button(pad: Pad): Int? = when (pad) {
        Pad.A -> RecompInput.SOUTH     // SDL_CONTROLLER_BUTTON_A
        Pad.B -> RecompInput.EAST      // SDL_CONTROLLER_BUTTON_B
        else -> RecompInput.button(pad)
    }

    override fun injectButton(pad: Pad, pressed: Boolean) {
        val b = button(pad) ?: return
        val token = tokens.getOrPut(b) { Any() }
        main.removeCallbacksAndMessages(token)
        if (pressed) {
            downAt[b] = SystemClock.uptimeMillis()
            call { TmcNative.nativeButton(b, true) }
        } else {
            // the controller is read once per frame: a tap shorter than that would be missed, so its release waits out the rest of MIN_PRESS_MS
            val at = (downAt[b] ?: 0L) + MIN_PRESS_MS
            if (at <= SystemClock.uptimeMillis()) call { TmcNative.nativeButton(b, false) }
            else main.postAtTime({ call { TmcNative.nativeButton(b, false) } }, token, at)
        }
    }

    override fun injectAxis(pad: Pad, value: Float) {
        val v = value.coerceIn(0f, 1f)
        when (pad) {
            Pad.L2 -> call { TmcNative.nativeAxis(RecompInput.AXIS_LTRIG, RecompInput.trigger(v)) }
            Pad.R2 -> call { TmcNative.nativeAxis(RecompInput.AXIS_RTRIG, RecompInput.trigger(v)) }
            // SDL: +Y is down; canonical "up" is positive
            Pad.LS_UP, Pad.LS_DOWN -> { stick[if (pad == Pad.LS_UP) 0 else 1] = v; call { TmcNative.nativeAxis(RecompInput.AXIS_LEFTY, RecompInput.stick(stick[0], stick[1])) } }
            Pad.LS_LEFT, Pad.LS_RIGHT -> { stick[if (pad == Pad.LS_LEFT) 2 else 3] = v; call { TmcNative.nativeAxis(RecompInput.AXIS_LEFTX, RecompInput.stick(stick[2], stick[3])) } }
            else -> {}
        }
    }

    private inline fun call(block: () -> Unit) {
        try { block() } catch (_: UnsatisfiedLinkError) { /* native library not loaded yet */ }
    }

    private companion object {
        const val FOUR_THREE = "view_4_3"
        const val MIN_PRESS_MS = 50L
    }
}
