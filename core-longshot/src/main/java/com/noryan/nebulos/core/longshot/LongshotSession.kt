package com.noryan.nebulos.core.longshot

import android.app.Activity
import android.os.Handler
import android.os.Looper
import android.os.Process
import com.noryan.nebulos.api.CoreSession
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.menu.SlotInfo
import com.noryan.nebulos.api.menu.StateSlotProvider
import com.noryan.nebulos.api.menu.StateSupport
import com.noryan.nebulos.recomp.RecompInput

/**
 * [CoreSession] of the Switch 2 Ocarina of Time core (own process): no save states (the game's own saves), no host pause (the shared menu opens over the running game with all
 * held inputs released), close ends the process, and canonical pads drive the SDL virtual gamepad (longshot-android/glue/vpad.c).
 */
class LongshotSession(
    private val activity: Activity,
    override val stateUnavailableReason: String,
    /** Canonical pad button -> SDL gamepad button (by LABEL: the port maps SDL positions the Switch way, east = A, south = B, north = X, west = Y). */
    private val face: (Pad) -> Int? = { p ->
        when (p) {
            Pad.A -> RecompInput.EAST
            Pad.B -> RecompInput.SOUTH
            Pad.X -> RecompInput.NORTH
            Pad.Y -> RecompInput.WEST
            else -> RecompInput.button(p)
        }
    },
) : CoreSession, StateSlotProvider, StateSupport {
    override fun slotInfo(slot: Int) = SlotInfo(slot, false)
    private val main = Handler(Looper.getMainLooper())
    var onNotice: (String) -> Unit = {}

    override fun pause() { call { LongshotPad.nativeReleaseAll() } }
    override fun resume() {}
    override fun saveState(slot: Int): Boolean { onNotice(stateUnavailableReason); return false }
    override fun loadState(slot: Int): Boolean { onNotice(stateUnavailableReason); return false }

    override fun close() {
        call { LongshotPad.nativeReleaseAll() }
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 250)
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 500)
    }

    private val dirs = FloatArray(8) // LS up/down/left/right, RS up/down/left/right

    override fun injectButton(pad: Pad, pressed: Boolean) {
        val b = face(pad) ?: return
        call { LongshotPad.nativeButton(b, pressed) }
    }

    override fun injectAxis(pad: Pad, value: Float) {
        val v = value.coerceIn(0f, 1f)
        call {
            when (pad) {
                Pad.L2 -> LongshotPad.nativeAxis(RecompInput.AXIS_LTRIG, RecompInput.trigger(v))
                Pad.R2 -> LongshotPad.nativeAxis(RecompInput.AXIS_RTRIG, RecompInput.trigger(v))
                Pad.LS_UP -> { dirs[0] = v; ly(0) }
                Pad.LS_DOWN -> { dirs[1] = v; ly(0) }
                Pad.LS_LEFT -> { dirs[2] = v; lx(0) }
                Pad.LS_RIGHT -> { dirs[3] = v; lx(0) }
                Pad.RS_UP -> { dirs[4] = v; ry() }
                Pad.RS_DOWN -> { dirs[5] = v; ry() }
                Pad.RS_LEFT -> { dirs[6] = v; rx() }
                Pad.RS_RIGHT -> { dirs[7] = v; rx() }
                else -> {}
            }
        }
    }

    // SDL: +Y is down; canonical "up" is positive.
    private fun lx(o: Int) = LongshotPad.nativeAxis(RecompInput.AXIS_LEFTX, RecompInput.stick(dirs[o + 2], dirs[o + 3]))
    private fun ly(o: Int) = LongshotPad.nativeAxis(RecompInput.AXIS_LEFTY, RecompInput.stick(dirs[o], dirs[o + 1]))
    private fun rx() = LongshotPad.nativeAxis(RecompInput.AXIS_RIGHTX, RecompInput.stick(dirs[6], dirs[7]))
    private fun ry() = LongshotPad.nativeAxis(RecompInput.AXIS_RIGHTY, RecompInput.stick(dirs[4], dirs[5]))

    private inline fun call(block: () -> Unit) {
        try { block() } catch (_: UnsatisfiedLinkError) { /* native library not loaded yet */ }
    }
}
