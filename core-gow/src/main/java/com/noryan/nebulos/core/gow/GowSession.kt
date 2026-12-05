package com.noryan.nebulos.core.gow

import android.os.Handler
import android.os.Looper
import android.os.Process
import com.noryan.nebulos.api.CoreSession
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.menu.SlotInfo
import com.noryan.nebulos.api.menu.StateSlotProvider
import com.noryan.nebulos.api.menu.StateSupport

/**
 * [CoreSession] for the God of War runtime (runs in the `:gow` process, same process as the game).
 *  - pause/resume : the guest freezes at its next checkpoint and sound is muted; the clocks are shifted on resume.
 *  - states       : none, a native port has no machine state to snapshot; the game's own memory card saves are used.
 *  - close        : release input, pause, finish the Activity and end the process (cold start every launch).
 *  - input        : canonical pads -> PS2 button masks and stick values ([GowInput]).
 */
internal class GowSession(private val activity: GowActivity) : CoreSession, StateSlotProvider, StateSupport {
    override val stateUnavailableReason: String = GowCore.STATE_UNAVAILABLE_REASON
    override fun slotInfo(slot: Int) = SlotInfo(slot, false)

    private val main = Handler(Looper.getMainLooper())

    override fun pause() { call { GowNative.nativeSetPaused(true) } }
    override fun resume() { call { GowNative.nativeSetPaused(false) } }

    override fun saveState(slot: Int): Boolean { activity.notice(stateUnavailableReason); return false }
    override fun loadState(slot: Int): Boolean { activity.notice(stateUnavailableReason); return false }

    override fun close() {
        call { GowNative.nativeReleaseAll() }
        call { GowNative.nativeSetPaused(false) }   // never leave the runtime blocked on a pause: it must be able to exit
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 250)
        // The memory card is written as soon as the game saves; the native loop is not torn down mid-frame.
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 600)
    }

    private val dirs = FloatArray(8) // LS up/down/left/right, RS up/down/left/right

    override fun injectButton(pad: Pad, pressed: Boolean) {
        val m = GowInput.button(pad) ?: return
        call { GowNative.nativeButton(m, pressed) }
    }

    override fun injectAxis(pad: Pad, value: Float) {
        val v = value.coerceIn(0f, 1f)
        call {
            when (pad) {
                Pad.L2 -> GowNative.nativeButton(GowInput.L2, v > GowInput.TRIGGER_ON)
                Pad.R2 -> GowNative.nativeButton(GowInput.R2, v > GowInput.TRIGGER_ON)
                Pad.LS_UP -> { dirs[0] = v; ly() }
                Pad.LS_DOWN -> { dirs[1] = v; ly() }
                Pad.LS_LEFT -> { dirs[2] = v; lx() }
                Pad.LS_RIGHT -> { dirs[3] = v; lx() }
                Pad.RS_UP -> { dirs[4] = v; ry() }
                Pad.RS_DOWN -> { dirs[5] = v; ry() }
                Pad.RS_LEFT -> { dirs[6] = v; rx() }
                Pad.RS_RIGHT -> { dirs[7] = v; rx() }
                else -> {}
            }
        }
    }

    // +1 = right / down (the pad's native convention); the right stick (camera) is inverted on both axes (user preference).
    private fun lx() = GowNative.nativeAxis(GowInput.AXIS_LX, GowInput.axis(dirs[2], dirs[3]))
    private fun ly() = GowNative.nativeAxis(GowInput.AXIS_LY, GowInput.axis(dirs[0], dirs[1]))
    private fun rx() = GowNative.nativeAxis(GowInput.AXIS_RX, -GowInput.axis(dirs[6], dirs[7]))
    private fun ry() = GowNative.nativeAxis(GowInput.AXIS_RY, -GowInput.axis(dirs[4], dirs[5]))

    private inline fun call(block: () -> Unit) {
        try { block() } catch (_: UnsatisfiedLinkError) { /* native library not loaded yet */ }
    }
}
