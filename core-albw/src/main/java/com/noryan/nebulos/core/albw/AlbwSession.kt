package com.noryan.nebulos.core.albw

import android.os.Handler
import android.os.Looper
import android.os.Process
import android.os.SystemClock
import com.noryan.nebulos.api.CoreSession
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.menu.SlotInfo
import com.noryan.nebulos.api.menu.StateSlotProvider
import com.noryan.nebulos.api.menu.StateSupport

/**
 * [CoreSession] of the port: the game is held while the Nebulos menu is open; save states are the port's own (its L3 shortcuts and its menu, L3 + R3).
 * Input goes to the game's program as SDL's controller buttons, each by the letter printed on it (the port plays by labels): A is SDL's south, B east,
 * X west, Y north.
 */
class AlbwSession(private val activity: AlbwActivity) : CoreSession, StateSlotProvider, StateSupport {
    private val main = Handler(Looper.getMainLooper())
    var onNotice: (String) -> Unit = {}
    @Volatile var paused = false; private set
    @Volatile var closing = false; private set
    private var buttons = 0
    private val dirs = FloatArray(8)       // left stick up/down/left/right, right stick up/down/left/right
    private val triggers = FloatArray(2)
    private val downAt = HashMap<Int, Long>()   // button -> uptime of its last press
    private val tokens = HashMap<Int, Any>()    // button -> its delayed release

    override val stateUnavailableReason = AlbwCore.STATE_UNAVAILABLE_REASON
    override fun slotInfo(slot: Int) = SlotInfo(slot, false)
    override fun saveState(slot: Int): Boolean { onNotice(stateUnavailableReason); return false }
    override fun loadState(slot: Int): Boolean { onNotice(stateUnavailableReason); return false }

    override fun pause() { paused = true; releaseAll(); call { activity.nativePause(true) } }
    override fun resume() { paused = false; call { activity.nativePause(false) } }

    /** The game is asked to end; the screen goes when it has (see [ended]), or after two seconds regardless. */
    override fun close() {
        if (closing) return
        closing = true
        releaseAll()
        call { activity.nativeQuit() }
        main.postDelayed({ ended() }, 2000)
    }

    fun ended() {
        if (!activity.isFinishing) activity.finishAndRemoveTask()
        main.postDelayed({ call { activity.nativeStop() }; Process.killProcess(Process.myPid()) }, 500)
    }

    @Synchronized fun releaseAll() {
        tokens.values.forEach { main.removeCallbacksAndMessages(it) }
        buttons = 0; dirs.fill(0f); triggers.fill(0f)
        send()
    }

    @Synchronized override fun injectButton(pad: Pad, pressed: Boolean) {
        if (pad == Pad.L2) { triggers[0] = if (pressed) 1f else 0f; send(); return }
        if (pad == Pad.R2) { triggers[1] = if (pressed) 1f else 0f; send(); return }
        val bit = bit(pad) ?: return
        val token = tokens.getOrPut(bit) { Any() }
        main.removeCallbacksAndMessages(token)
        if (pressed) {
            downAt[bit] = SystemClock.uptimeMillis()
            set(bit, true)
        } else {
            // the game reads the controller once per frame: a tap shorter than that would be missed, so its release waits out the rest of MIN_PRESS_MS
            val at = (downAt[bit] ?: 0L) + MIN_PRESS_MS
            if (at <= SystemClock.uptimeMillis()) set(bit, false) else main.postAtTime({ set(bit, false) }, token, at)
        }
    }

    @Synchronized private fun set(bit: Int, down: Boolean) {
        buttons = if (down) buttons or (1 shl bit) else buttons and (1 shl bit).inv()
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

    // SDL's axes: down is positive
    private fun send() = call {
        activity.nativePad(buttons, dirs[3] - dirs[2], dirs[1] - dirs[0], dirs[7] - dirs[6], dirs[5] - dirs[4], triggers[0], triggers[1])
    }

    private inline fun call(block: () -> Unit) {
        try { block() } catch (_: UnsatisfiedLinkError) { /* native library not loaded */ }
    }

    companion object {
        private const val MIN_PRESS_MS = 50L

        /** SDL_GamepadButton of a button, by its printed name. */
        fun bit(pad: Pad): Int? = when (pad) {
            Pad.A -> 0
            Pad.B -> 1
            Pad.X -> 2
            Pad.Y -> 3
            Pad.SELECT -> 4
            Pad.START -> 6
            Pad.L3 -> 7
            Pad.R3 -> 8
            Pad.L1 -> 9
            Pad.R1 -> 10
            Pad.DPAD_UP -> 11
            Pad.DPAD_DOWN -> 12
            Pad.DPAD_LEFT -> 13
            Pad.DPAD_RIGHT -> 14
            else -> null
        }
    }
}
