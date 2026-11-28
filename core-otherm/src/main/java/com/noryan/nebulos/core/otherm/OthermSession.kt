package com.noryan.nebulos.core.otherm

import android.app.Activity
import android.os.Handler
import android.os.Looper
import android.os.Process
import com.noryan.nebulos.api.CoreSession
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.menu.SlotInfo
import com.noryan.nebulos.api.menu.StateBackup
import com.noryan.nebulos.api.menu.StateSlotProvider
import com.noryan.nebulos.api.menu.StateSupport
import com.noryan.nebulos.api.menu.StateUndoSupport
import com.noryan.nebulos.recomp.RecompInput
import com.noryan.recompsdl.RecompPad
import java.io.File

/**
 * [CoreSession] of the port: the game stands still while the menu is open; save states are the port's own, one file per slot in [states]; input goes to the SDL
 * virtual gamepad. The port's controls (a Dolphin Wii Remote profile) are made for an Xbox-style pad by POSITION: bottom = jump, left = shoot, right = morph
 * ball, top = the remote's A; R2 aims, L2 tilts. The face buttons here go by label on an A-at-the-bottom handheld: A -> bottom, B -> right, X -> left, Y -> top.
 */
class OthermSession(private val activity: Activity) : CoreSession, StateSlotProvider, StateSupport, StateUndoSupport {
    private val main = Handler(Looper.getMainLooper())
    var onNotice: (String) -> Unit = {}
    /** The folder the port writes its states to, once the game files are ready. */
    @Volatile var states: File? = null
    @Volatile var paused = false; private set
    private val dirs = FloatArray(8)   // left stick up/down/left/right, right stick up/down/left/right

    override val stateUnavailableReason: String? = null
    private fun stateFile(slot: Int): File? = states?.let { File(it, "slot$slot.state") }

    override fun slotInfo(slot: Int): SlotInfo {
        val f = stateFile(slot)?.takeIf { it.isFile && it.length() > 0 } ?: return SlotInfo(slot, false)
        return SlotInfo(slot, true, f.lastModified())
    }

    override fun saveState(slot: Int): Boolean = state(slot, false)
    override fun loadState(slot: Int): Boolean {
        if (!slotInfo(slot).exists) return false
        return state(slot, true)
    }

    private fun state(slot: Int, load: Boolean): Boolean {
        if (states == null || Looper.myLooper() == Looper.getMainLooper()) return false
        return try { OthermNative.nativeState(slot, load) } catch (_: UnsatisfiedLinkError) { false }
    }

    override fun prepareUndo(slot: Int) { stateFile(slot)?.let { StateBackup.prepare(it, null) } }
    override fun commitUndo(slot: Int, saved: Boolean) { stateFile(slot)?.let { StateBackup.commit(it, null, saved) } }
    override fun canUndoSave(slot: Int) = stateFile(slot)?.let { StateBackup.canUndo(it) } ?: false
    override fun undoSave(slot: Int) = stateFile(slot)?.let { StateBackup.undo(it, null) } ?: false

    private var inBackground = false
    override fun pause() { paused = true; releaseAll(); hostPause() }
    override fun resume() { paused = false; hostPause() }
    /** The app left the screen (or came back): the game stands still meanwhile, whatever the menu does. */
    fun background(away: Boolean) { inBackground = away; if (away) releaseAll(); hostPause() }
    private fun hostPause() = call { OthermNative.nativeHostPause(paused || inBackground) }

    override fun close() {
        releaseAll()
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 250)
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 500)
    }

    fun releaseAll() {
        dirs.fill(0f)
        call { RecompPad.nativeReleaseAll() }
    }

    private fun button(pad: Pad): Int? = when (pad) {
        Pad.A -> RecompInput.SOUTH
        Pad.B -> RecompInput.EAST
        Pad.X -> RecompInput.WEST
        Pad.Y -> RecompInput.NORTH
        else -> RecompInput.button(pad)
    }

    override fun injectButton(pad: Pad, pressed: Boolean) {
        if (pad == Pad.L2 || pad == Pad.R2) { injectAxis(pad, if (pressed) 1f else 0f); return }
        val b = button(pad) ?: return
        call { RecompPad.nativeButton(b, pressed) }
    }

    override fun injectAxis(pad: Pad, value: Float) {
        val v = value.coerceIn(0f, 1f)
        call {
            when (pad) {
                Pad.L2 -> RecompPad.nativeAxis(RecompInput.AXIS_LTRIG, RecompInput.trigger(v))
                Pad.R2 -> RecompPad.nativeAxis(RecompInput.AXIS_RTRIG, RecompInput.trigger(v))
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
    private fun lx(o: Int) = RecompPad.nativeAxis(RecompInput.AXIS_LEFTX, RecompInput.stick(dirs[o + 2], dirs[o + 3]))
    private fun ly(o: Int) = RecompPad.nativeAxis(RecompInput.AXIS_LEFTY, RecompInput.stick(dirs[o], dirs[o + 1]))
    private fun rx() = RecompPad.nativeAxis(RecompInput.AXIS_RIGHTX, RecompInput.stick(dirs[6], dirs[7]))
    private fun ry() = RecompPad.nativeAxis(RecompInput.AXIS_RIGHTY, RecompInput.stick(dirs[4], dirs[5]))

    private inline fun call(block: () -> Unit) {
        try { block() } catch (_: UnsatisfiedLinkError) { /* native library not loaded */ }
    }
}
