package com.noryan.nebulos.core.nsmbu

import android.os.Handler
import android.os.Looper
import android.os.Process
import com.noryan.nebulos.api.CoreSession
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.menu.SlotInfo
import com.noryan.nebulos.api.menu.StateSlotProvider
import com.noryan.nebulos.api.menu.StateSupport

/**
 * [CoreSession] of the port: the game is paused while the menu is open; no save states (the game's own saves). Input goes to the game's program as the
 * bits of the port's link.h, which are named by Android's button positions (A = bottom, B = right, X = left, Y = top) and which the port turns into the
 * Switch's by position (bit B = the Switch's A). Canonical Pad.A/B/X/Y go to the Switch's A/B/X/Y, as in the other Switch cores.
 */
class NsmbuSession(private val activity: NsmbuActivity) : CoreSession, StateSlotProvider, StateSupport {
    private val main = Handler(Looper.getMainLooper())
    var onNotice: (String) -> Unit = {}
    @Volatile var paused = false; private set
    @Volatile var closing = false; private set
    private var buttons = 0
    private val dirs = FloatArray(8)   // left stick up/down/left/right, right stick up/down/left/right
    private val triggers = FloatArray(2)

    override val stateUnavailableReason = NsmbuCore.STATE_UNAVAILABLE_REASON
    override fun slotInfo(slot: Int) = SlotInfo(slot, false)
    override fun saveState(slot: Int): Boolean { onNotice(stateUnavailableReason); return false }
    override fun loadState(slot: Int): Boolean { onNotice(stateUnavailableReason); return false }

    override fun pause() { paused = true; releaseAll(); call { activity.nativePause(true) } }
    override fun resume() { paused = false; call { activity.nativePause(false) } }

    override fun close() {
        closing = true
        releaseAll()
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 250)
        main.postDelayed({ call { activity.nativeStop() }; Process.killProcess(Process.myPid()) }, 500)
    }

    @Synchronized fun releaseAll() {
        buttons = 0; dirs.fill(0f); triggers.fill(0f)
        send()
    }

    @Synchronized override fun injectButton(pad: Pad, pressed: Boolean) {
        val bit = when (pad) {
            Pad.B -> 0
            Pad.A -> 1
            Pad.Y -> 2
            Pad.X -> 3
            Pad.L1 -> 4
            Pad.R1 -> 5
            Pad.SELECT -> 8
            Pad.START -> 9
            Pad.L3 -> 10
            Pad.R3 -> 11
            Pad.DPAD_UP -> 12
            Pad.DPAD_DOWN -> 13
            Pad.DPAD_LEFT -> 14
            Pad.DPAD_RIGHT -> 15
            Pad.L2 -> { triggers[0] = if (pressed) 1f else 0f; send(); return }
            Pad.R2 -> { triggers[1] = if (pressed) 1f else 0f; send(); return }
            else -> return
        }
        buttons = if (pressed) buttons or (1 shl bit) else buttons and (1 shl bit).inv()
        send()
    }

    @Synchronized override fun injectAxis(pad: Pad, value: Float) {
        val v = value.coerceIn(0f, 1f)
        when (pad) {
            Pad.L2 -> triggers[0] = v
            Pad.R2 -> triggers[1] = v
            Pad.LS_UP -> dirs[0] = v
            Pad.LS_DOWN -> dirs[1] = v
            Pad.LS_LEFT -> dirs[2] = v
            Pad.LS_RIGHT -> dirs[3] = v
            Pad.RS_UP -> dirs[4] = v
            Pad.RS_DOWN -> dirs[5] = v
            Pad.RS_LEFT -> dirs[6] = v
            Pad.RS_RIGHT -> dirs[7] = v
            else -> return
        }
        send()
    }

    // the program takes Android's axes: down is positive
    private fun send() = call {
        activity.nativePad(buttons, dirs[3] - dirs[2], dirs[1] - dirs[0], dirs[7] - dirs[6], dirs[5] - dirs[4], triggers[0], triggers[1])
    }

    private inline fun call(block: () -> Unit) {
        try { block() } catch (_: UnsatisfiedLinkError) { /* native library not loaded */ }
    }
}
