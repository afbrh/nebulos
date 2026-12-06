package com.noryan.nebulos.core.rac2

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
 * The shared menu's [CoreSession] for rac-rs: canonical Nebulos pads become the XInput report the game's pad layer takes (Rac2Activity.nativePad).
 * Positions: Nebulos A (right) = XInput B, Nebulos B (bottom) = XInput A, X (top) = XInput Y, Y (left) = XInput X; so Cross/Circle/Triangle/Square sit where a PS2 pad has them.
 */
class Rac2Session(
    private val activity: Activity,
    override val stateUnavailableReason: String,
    private val push: (buttons: Int, lt: Int, rt: Int, lx: Int, ly: Int, rx: Int, ry: Int) -> Unit,
) : CoreSession, StateSlotProvider, StateSupport {
    override fun slotInfo(slot: Int) = SlotInfo(slot, false)
    private val main = Handler(Looper.getMainLooper())
    var onNotice: (String) -> Unit = {}

    private var buttons = 0
    private var lt = 0
    private var rt = 0
    private val dirs = FloatArray(8) // LS up/down/left/right, RS up/down/left/right

    override fun pause() { buttons = 0; lt = 0; rt = 0; dirs.fill(0f); send() }
    override fun resume() {}
    override fun saveState(slot: Int): Boolean { onNotice(stateUnavailableReason); return false }
    override fun loadState(slot: Int): Boolean { onNotice(stateUnavailableReason); return false }

    override fun close() {
        pause()
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 250)
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 500)
    }

    private fun bit(pad: Pad): Int = when (pad) {
        Pad.DPAD_UP -> 0x1; Pad.DPAD_DOWN -> 0x2; Pad.DPAD_LEFT -> 0x4; Pad.DPAD_RIGHT -> 0x8
        Pad.START -> 0x10; Pad.SELECT -> 0x20; Pad.L3 -> 0x40; Pad.R3 -> 0x80
        Pad.L1 -> 0x100; Pad.R1 -> 0x200
        Pad.B -> 0x1000; Pad.A -> 0x2000; Pad.Y -> 0x4000; Pad.X -> 0x8000
        else -> 0
    }

    override fun injectButton(pad: Pad, pressed: Boolean) {
        val b = bit(pad)
        if (b != 0) { buttons = if (pressed) buttons or b else buttons and b.inv(); send() }
    }

    override fun injectAxis(pad: Pad, value: Float) {
        val v = value.coerceIn(0f, 1f)
        when (pad) {
            Pad.L2 -> lt = (v * 255f).toInt()
            Pad.R2 -> rt = (v * 255f).toInt()
            Pad.LS_UP -> dirs[0] = v; Pad.LS_DOWN -> dirs[1] = v; Pad.LS_LEFT -> dirs[2] = v; Pad.LS_RIGHT -> dirs[3] = v
            Pad.RS_UP -> dirs[4] = v; Pad.RS_DOWN -> dirs[5] = v; Pad.RS_LEFT -> dirs[6] = v; Pad.RS_RIGHT -> dirs[7] = v
            else -> return
        }
        send()
    }

    // XInput: +Y is up, the same as the canonical "up".
    private fun st(neg: Float, pos: Float) = ((pos - neg) * 32767f).toInt().coerceIn(-32768, 32767)

    private fun send() {
        try { push(buttons, lt, rt, st(dirs[2], dirs[3]), st(dirs[1], dirs[0]), st(dirs[6], dirs[7]), st(dirs[5], dirs[4])) }
        catch (_: UnsatisfiedLinkError) { /* native library not loaded yet */ }
    }
}
