package com.noryan.nebulos.core.mm3d

import android.app.Activity
import android.os.SystemClock
import com.noryan.nebulos.api.CoreSession
import com.noryan.nebulos.api.FastForwardSupport
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.ToggleOptionSupport
import com.noryan.nebulos.api.menu.SlotInfo
import com.noryan.nebulos.api.menu.StateSlotProvider
import org.citra.citra_emu.NativeLibrary
import org.citra.citra_emu.NativeLibrary.ButtonType as B

/**
 * CoreSession over the fork's NativeLibrary (lives in the `:mm3d` process). Same approach as the old Azahar core: native
 * pause flag, real emulator save states (slots 1..10 used by the shared menu), 5x temporary frame limit for fast forward.
 * Save/load: the native emu thread only services the signals while running, so a paused session is briefly un-paused.
 */
class Mm3dSession(private val activity: Activity) : CoreSession, StateSlotProvider, FastForwardSupport, ToggleOptionSupport {
    @Volatile var paused = false
        private set
    private val stick = FloatArray(4)

    override fun setFastForward(on: Boolean): Boolean = try {
        if (on) NativeLibrary.setTemporaryFrameLimit(FastForwardSupport.MAX_MULTIPLIER * 100.0)
        else NativeLibrary.disableTemporaryFrameLimit()
        true
    } catch (_: Throwable) { false }

    // Row "Majora ReMasked Settings": closes the Nebulos menu and opens the fork's own settings (HUD, camera, graphics ...).
    override val toggleLabel = "ReMasked Settings"
    override fun toggleValue() = false
    override fun toggle(): Boolean {
        val a = activity as? org.citra.citra_emu.activities.EmulationActivity ?: return false
        Mm3dHost.closeMenu()
        return a.openReMaskedSettings()
    }

    override fun pause() { paused = true; NativeLibrary.pauseEmulation() }
    override fun resume() { paused = false; NativeLibrary.unPauseEmulation() }

    private fun infoFor(slot: Int): NativeLibrary.SaveStateInfo? =
        runCatching { NativeLibrary.getSavestateInfo()?.firstOrNull { it.slot == slot } }.getOrNull()

    override fun slotInfo(slot: Int): SlotInfo {
        val i = infoFor(slot)
        return SlotInfo(slot, i != null, i?.time?.time ?: 0L)
    }

    override fun saveState(slot: Int): Boolean {
        if (!NativeLibrary.isRunning() || slot !in 0 until NativeLibrary.SAVESTATE_SLOT_COUNT) return false
        val startSec = System.currentTimeMillis() / 1000 * 1000
        val wasPaused = paused
        if (wasPaused) NativeLibrary.unPauseEmulation()
        NativeLibrary.saveState(slot)
        var ok = false
        val deadline = SystemClock.uptimeMillis() + 4000
        while (SystemClock.uptimeMillis() < deadline) {
            Thread.sleep(60)
            val t = infoFor(slot)?.time?.time
            if (t != null && t >= startSec) { ok = true; break }
        }
        if (wasPaused) NativeLibrary.pauseEmulation()
        return ok
    }

    override fun loadState(slot: Int): Boolean {
        if (!NativeLibrary.isRunning() || infoFor(slot) == null) return false
        paused = false
        NativeLibrary.unPauseEmulation()
        NativeLibrary.loadState(slot)
        Thread.sleep(250)
        return true
    }

    override fun close() {
        Mm3dHost.closing = true
        NativeLibrary.stopEmulation()
        activity.runOnUiThread { activity.finish() }
    }

    override fun injectButton(pad: Pad, pressed: Boolean) {
        val id = when (pad) {
            Pad.A -> B.BUTTON_A; Pad.B -> B.BUTTON_B; Pad.X -> B.BUTTON_X; Pad.Y -> B.BUTTON_Y // Nintendo family: 1:1
            Pad.L1 -> B.TRIGGER_L; Pad.R1 -> B.TRIGGER_R
            Pad.L2 -> B.BUTTON_ZL; Pad.R2 -> B.BUTTON_ZR
            Pad.START -> B.BUTTON_START; Pad.SELECT -> B.BUTTON_SELECT
            Pad.DPAD_UP -> B.DPAD_UP; Pad.DPAD_DOWN -> B.DPAD_DOWN; Pad.DPAD_LEFT -> B.DPAD_LEFT; Pad.DPAD_RIGHT -> B.DPAD_RIGHT
            else -> return
        }
        NativeLibrary.onGamePadEvent(NativeLibrary.TOUCHSCREEN_DEVICE, id,
            if (pressed) NativeLibrary.ButtonState.PRESSED else NativeLibrary.ButtonState.RELEASED)
    }

    override fun injectAxis(pad: Pad, value: Float) {
        val v = value.coerceIn(0f, 1f)
        when (pad) {
            Pad.LS_LEFT, Pad.LS_RIGHT, Pad.LS_UP, Pad.LS_DOWN -> {
                when (pad) { Pad.LS_LEFT -> neg(0, v); Pad.LS_RIGHT -> pos(0, v); Pad.LS_UP -> neg(1, v); else -> pos(1, v) }
                NativeLibrary.onGamePadMoveEvent(NativeLibrary.TOUCHSCREEN_DEVICE, B.STICK_LEFT, stick[0], stick[1])
            }
            Pad.RS_LEFT, Pad.RS_RIGHT, Pad.RS_UP, Pad.RS_DOWN -> {
                when (pad) { Pad.RS_LEFT -> neg(2, v); Pad.RS_RIGHT -> pos(2, v); Pad.RS_UP -> neg(3, v); else -> pos(3, v) }
                NativeLibrary.onGamePadMoveEvent(NativeLibrary.TOUCHSCREEN_DEVICE, B.STICK_C, stick[2], stick[3])
            }
            else -> {}
        }
    }

    private val negV = FloatArray(4); private val posV = FloatArray(4)
    private fun neg(i: Int, v: Float) { negV[i] = v; stick[i] = posV[i] - negV[i] }
    private fun pos(i: Int, v: Float) { posV[i] = v; stick[i] = posV[i] - negV[i] }
}
