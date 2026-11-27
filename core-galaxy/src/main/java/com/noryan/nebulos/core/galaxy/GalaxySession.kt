package com.noryan.nebulos.core.galaxy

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
 * [CoreSession] of the Galaxy core (Nebula, own process); the shared recomp cores' session with Nebula's virtual pad. The port is not an emulator:
 *  - states : none (the game's own saves are used), so the menu greys both rows with [stateUnavailableReason];
 *  - pause  : the runtime has no host pause; the shared menu simply opens over the running game, controller input is held back by the
 *             router while the menu is open (all held inputs are released);
 *  - close  : finish the Activity and end the process (the runtime calls exit() when its window goes, and reserves ~12.8 GB of guest
 *             address space: never reused, a cold start every launch like the other cores);
 *  - input  : canonical pads -> the SDL virtual gamepad ([RecompInput], recomp_vpad.c).
 */
class GalaxySession(
    private val activity: Activity,
    override val stateUnavailableReason: String,
) : CoreSession, StateSlotProvider, StateSupport {
    override fun slotInfo(slot: Int) = SlotInfo(slot, false)
    private val main = Handler(Looper.getMainLooper())
    var onNotice: (String) -> Unit = {}

    override fun pause() { releaseAll() }
    override fun resume() {}
    override fun saveState(slot: Int): Boolean { onNotice(stateUnavailableReason); return false }
    override fun loadState(slot: Int): Boolean { onNotice(stateUnavailableReason); return false }

    override fun close() {
        releaseAll()
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 250)
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 500)
    }

    fun releaseAll() {
        shooting.clear()
        call { GalaxyPad.nativeReleaseAll() }
    }

    private val dirs = FloatArray(8) // LS up/down/left/right, RS up/down/left/right
    private val shooting = mutableSetOf<Pad>() // X and R2 both press the one SDL button that is Wii B

    override fun injectButton(pad: Pad, pressed: Boolean) {
        if (pad == Pad.X) return shoot(pad, pressed)
        val b = button(pad) ?: return
        call { GalaxyPad.nativeButton(b, pressed) }
    }

    /**
     * Canonical pad button -> SDL gamepad button, chosen by what Nebula binds to it (its Xbox-layout defaults: South = Wii A, East = "jump in play, back in menus",
     * West = spin, left shoulder = Wii B, left stick = camera). The same layout as the Super Mario Galaxy 2 core: A = jump / confirm, B = jump (back in menus),
     * X and R2 = shoot Star Bits (Wii B), Y and R1 = spin, L1 = center the camera, L2 = crouch.
     */
    private fun button(pad: Pad): Int? = when (pad) {
        Pad.A -> RecompInput.SOUTH
        Pad.B -> RecompInput.EAST
        Pad.Y -> RecompInput.WEST
        Pad.L1 -> RecompInput.LEFT_STICK
        else -> RecompInput.button(pad)
    }

    private fun shoot(source: Pad, pressed: Boolean) {
        if (pressed) shooting.add(source) else shooting.remove(source)
        call { GalaxyPad.nativeButton(RecompInput.LEFT_SHOULDER, shooting.isNotEmpty()) }
    }

    override fun injectAxis(pad: Pad, value: Float) {
        val v = value.coerceIn(0f, 1f)
        call {
            when (pad) {
                Pad.L2 -> GalaxyPad.nativeAxis(RecompInput.AXIS_LTRIG, RecompInput.trigger(v))
                Pad.R2 -> shoot(Pad.R2, v > 0.4f) // Nebula binds the right trigger to spin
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
    private fun lx(o: Int) = GalaxyPad.nativeAxis(RecompInput.AXIS_LEFTX, RecompInput.stick(dirs[o + 2], dirs[o + 3]))
    private fun ly(o: Int) = GalaxyPad.nativeAxis(RecompInput.AXIS_LEFTY, RecompInput.stick(dirs[o], dirs[o + 1]))
    private fun rx() = GalaxyPad.nativeAxis(RecompInput.AXIS_RIGHTX, RecompInput.stick(dirs[6], dirs[7]))
    private fun ry() = GalaxyPad.nativeAxis(RecompInput.AXIS_RIGHTY, RecompInput.stick(dirs[4], dirs[5]))

    private inline fun call(block: () -> Unit) {
        try { block() } catch (_: UnsatisfiedLinkError) { /* native library not loaded yet */ }
    }
}
