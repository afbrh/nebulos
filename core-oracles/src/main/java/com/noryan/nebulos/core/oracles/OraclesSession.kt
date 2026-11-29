package com.noryan.nebulos.core.oracles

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
import org.oracles.NebulosBridge
import java.io.File

/**
 * [com.noryan.nebulos.api.CoreSession] of the Oracles core (own process). The game is held while the menu is open; save states are the port's own,
 * copied between a folder of the game's and the shared Nebulos state folder.
 *
 * Controls: buttons go to the SDL virtual controller by position (A is A, B is B). Start and Select are the game's. With "X/Y Items" on, X and Y
 * hold an item each (open the inventory, then press X or Y on an item). Holding R2 fast-forwards. The left stick moves like the D-pad.
 */
class OraclesSession(private val activity: Activity, context: Context, romPath: String) :
    CoreSessionBase(context, "oracles", romPath), OptionCycleSupport, ToggleOptionSupport, SecondToggleOptionSupport {
    private val main = Handler(Looper.getMainLooper())
    private val prefs = activity.getSharedPreferences("oracles", Context.MODE_PRIVATE)
    private val stick = FloatArray(4)   // left stick up/down/left/right
    @Volatile var game: OraclesFiles.Game? = null

    private val fourThree get() = prefs.getBoolean(FOUR_THREE, true)

    /** Once the game's library is loaded, and after a change in the menu. */
    fun applySettings() = call { NebulosBridge.configure(fourThree, if (toggleValue()) 4 else 2, secondToggleValue()) }

    // ---- menu rows ----
    override val optionLabel = "View"
    override fun optionValue() = if (fourThree) "4:3" else "Original"
    override fun cycleOption(): Boolean { prefs.edit().putBoolean(FOUR_THREE, !fourThree).apply(); applySettings(); return true }
    override fun cycleOptionBack(): Boolean = cycleOption()

    override val toggleLabel = "X/Y Items"
    override fun toggleValue() = prefs.getBoolean(ITEMS, false)
    override fun toggle(): Boolean { prefs.edit().putBoolean(ITEMS, !toggleValue()).apply(); applySettings(); return true }

    override val secondToggleLabel = "Fast Text"
    override fun secondToggleValue() = prefs.getBoolean(FAST_TEXT, false)
    override fun secondToggle(): Boolean { prefs.edit().putBoolean(FAST_TEXT, !secondToggleValue()).apply(); applySettings(); return true }

    // ---- pause, states, close ----
    override fun pause() { releaseAll(); call { NebulosBridge.setMenuOpen(true) } }
    override fun resume() { call { NebulosBridge.setMenuOpen(false) } }

    /** Where a state passes through: slot 1 of the port's format, in a folder of its own beside the game's. */
    private fun portState(g: OraclesFiles.Game) = File(g.data, "${g.id}/nebulos/state_1")

    override fun writeState(slot: Int, file: File): Boolean = try {
        val g = game
        if (g == null) false
        else {
            val state = portState(g)
            state.delete()
            NebulosBridge.saveState()
            if (!await() || !state.isFile) false
            else {
                file.parentFile?.mkdirs()
                val part = File(file.path + ".part")
                state.copyTo(part, overwrite = true)
                val ok = part.renameTo(file)
                if (ok) OraclesFiles.writeThumbnail(File(state.path + ".thumb"), thumbnailPath(slot))
                ok
            }
        }
    } catch (t: Throwable) {
        android.util.Log.e(TAG, "save state failed", t); false
    }

    override fun readState(slot: Int, file: File): Boolean = try {
        val g = game
        if (g == null) false
        else {
            val state = portState(g)
            state.parentFile?.mkdirs()
            file.copyTo(state, overwrite = true)
            NebulosBridge.loadState()
            await()
        }
    } catch (t: Throwable) {
        android.util.Log.e(TAG, "load state failed", t); false
    }

    /** Called off the main thread: the state is taken at the game's next moment. */
    private fun await(): Boolean {
        val end = SystemClock.uptimeMillis() + STATE_TIMEOUT_MS
        while (SystemClock.uptimeMillis() < end) {
            val r = NebulosBridge.stateResult()
            if (r != 0) return r > 0
            Thread.sleep(30)
        }
        NebulosBridge.cancelState()
        return false
    }

    /** The game saves and ends, and its screen with it; the process is ended if that takes too long. */
    override fun close() {
        releaseAll()
        call { NebulosBridge.quit() }
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 2000)
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 2500)
    }

    // ---- input ----
    fun releaseAll() {
        stick.fill(0f)
        call { RecompPad.nativeReleaseAll() }
    }

    override fun injectButton(pad: Pad, pressed: Boolean) = call {
        RecompInput.button(pad)?.let { RecompPad.nativeButton(it, pressed) }
    }

    override fun injectAxis(pad: Pad, value: Float) = call {
        val v = value.coerceIn(0f, 1f)
        when (pad) {
            Pad.L2 -> RecompPad.nativeAxis(RecompInput.AXIS_LTRIG, RecompInput.trigger(v))
            Pad.R2 -> RecompPad.nativeAxis(RecompInput.AXIS_RTRIG, RecompInput.trigger(v))
            // SDL: +Y is down; canonical "up" is positive
            Pad.LS_UP, Pad.LS_DOWN -> { stick[if (pad == Pad.LS_UP) 0 else 1] = v; RecompPad.nativeAxis(RecompInput.AXIS_LEFTY, RecompInput.stick(stick[0], stick[1])) }
            Pad.LS_LEFT, Pad.LS_RIGHT -> { stick[if (pad == Pad.LS_LEFT) 2 else 3] = v; RecompPad.nativeAxis(RecompInput.AXIS_LEFTX, RecompInput.stick(stick[2], stick[3])) }
            else -> {}
        }
    }

    private inline fun call(block: () -> Unit) {
        try { block() } catch (_: UnsatisfiedLinkError) { /* native library not loaded yet */ }
    }

    private companion object {
        const val TAG = "OraclesSession"
        const val FOUR_THREE = "view_4_3"
        const val ITEMS = "xy_items"
        const val FAST_TEXT = "fast_text"
        const val STATE_TIMEOUT_MS = 8000L
    }
}
