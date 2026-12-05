package com.noryan.nebulos.core.melee

import android.app.Activity
import android.os.Handler
import android.os.Looper
import android.os.Process
import com.noryan.nebulos.api.CoreSession
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.menu.SlotInfo
import com.noryan.nebulos.api.menu.StateSlotProvider
import com.noryan.nebulos.api.menu.StateSupport

/**
 * [CoreSession] of the Melee core (own process). The Source Port is not an emulator: no save states (the memory card files are the game's saves), the shared menu pauses the host's clock,
 * close = finish and end the process. Input: canonical pads -> the host's one SDL virtual controller (port/android/virtual_pad.cpp), the GameCube's layout on an Xbox-style pad
 * (SDL A/B/X/Y = the GameCube's, the right shoulder = Z, the triggers = L and R, the left stick = the stick, the right stick = the C-stick).
 */
class MeleeSession(private val activity: Activity, override val stateUnavailableReason: String) : CoreSession, StateSlotProvider, StateSupport {
    override fun slotInfo(slot: Int) = SlotInfo(slot, false)
    private val main = Handler(Looper.getMainLooper())
    var onNotice: (String) -> Unit = {}
    private val held = HashSet<Int>()
    private val dirs = FloatArray(8)   // LS up/down/left/right, RS up/down/left/right
    @Volatile private var ready = false

    /** The host attaches its virtual pad when it starts; calls before that are harmless (the native side ignores them). */
    fun start() { ready = true; releaseAll() }

    override fun pause() { releaseAll(); runCatching { nativePause(true) } }
    override fun resume() { runCatching { nativePause(false) } }
    override fun saveState(slot: Int): Boolean { onNotice(stateUnavailableReason); return false }
    override fun loadState(slot: Int): Boolean { onNotice(stateUnavailableReason); return false }

    override fun close() {
        releaseAll()
        runCatching { nativePause(false) }
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 250)
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 500)
    }

    private fun releaseAll() {
        if (!ready) return
        runCatching {
            for (b in held.toList()) nativeButton(b, false)
            held.clear()
            for (a in 0..3) nativeAxis(a, 0)
            nativeAxis(AXIS_LT, -32768); nativeAxis(AXIS_RT, -32768)
            dirs.fill(0f)
        }
    }

    private fun button(p: Pad): Int? = when (p) {
        Pad.A -> 0; Pad.B -> 1; Pad.X -> 2; Pad.Y -> 3
        Pad.START -> 6
        Pad.L1 -> 9
        Pad.R1 -> 10   // the GameCube's Z
        Pad.DPAD_UP -> 11; Pad.DPAD_DOWN -> 12; Pad.DPAD_LEFT -> 13; Pad.DPAD_RIGHT -> 14
        else -> null
    }

    override fun injectButton(pad: Pad, pressed: Boolean) {
        if (!ready) return
        val b = button(pad) ?: return
        synchronized(held) { if (pressed) held += b else held -= b }
        runCatching { nativeButton(b, pressed) }
    }

    private fun axis(v: Float) = (v.coerceIn(-1f, 1f) * 32767f).toInt()

    override fun injectAxis(pad: Pad, value: Float) {
        if (!ready) return
        val v = value.coerceIn(0f, 1f)
        runCatching {
            when (pad) {
                Pad.L2 -> nativeAxis(AXIS_LT, (v * 32767f).toInt())    // a trigger rests at 0 in SDL's range 0..32767
                Pad.R2 -> nativeAxis(AXIS_RT, (v * 32767f).toInt())
                Pad.LS_UP -> { dirs[0] = v; nativeAxis(1, axis(dirs[1] - dirs[0])) }
                Pad.LS_DOWN -> { dirs[1] = v; nativeAxis(1, axis(dirs[1] - dirs[0])) }
                Pad.LS_LEFT -> { dirs[2] = v; nativeAxis(0, axis(dirs[3] - dirs[2])) }
                Pad.LS_RIGHT -> { dirs[3] = v; nativeAxis(0, axis(dirs[3] - dirs[2])) }
                Pad.RS_UP -> { dirs[4] = v; nativeAxis(3, axis(dirs[5] - dirs[4])) }
                Pad.RS_DOWN -> { dirs[5] = v; nativeAxis(3, axis(dirs[5] - dirs[4])) }
                Pad.RS_LEFT -> { dirs[6] = v; nativeAxis(2, axis(dirs[7] - dirs[6])) }
                Pad.RS_RIGHT -> { dirs[7] = v; nativeAxis(2, axis(dirs[7] - dirs[6])) }
                else -> {}
            }
        }
    }

    companion object {
        const val AXIS_LT = 4
        const val AXIS_RT = 5
        @JvmStatic external fun nativeButton(button: Int, pressed: Boolean)
        @JvmStatic external fun nativeAxis(axis: Int, value: Int)
        @JvmStatic external fun nativePause(on: Boolean)
    }
}
