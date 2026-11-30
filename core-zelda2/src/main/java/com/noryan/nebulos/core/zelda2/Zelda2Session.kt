package com.noryan.nebulos.core.zelda2

import android.app.Activity
import android.content.Context
import android.os.Handler
import android.os.Looper
import android.os.Process
import android.os.SystemClock
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.menu.CoreSessionBase
import com.noryan.nebulos.recomp.RecompInput
import java.io.File

/**
 * [com.noryan.nebulos.api.CoreSession] of the Zelda II core (own process). The game is paused while the menu is open; save states are the runtime's
 * snapshots, kept in the shared Nebulos state folder.
 *
 * Input: canonical pads -> the one SDL virtual controller, chosen by the runtime's default bindings (SDL A = NES A, SDL X = NES B): Nebulos A = A (jump),
 * B and Y = B (sword); the left stick works as the D-pad. L1 and R1 held together are Up + A on the NES's second controller, which is how the game saves
 * and quits from its pause screen.
 */
class Zelda2Session(private val activity: Activity, context: Context, romPath: String) : CoreSessionBase(context, "zelda2", romPath) {
    private val main = Handler(Looper.getMainLooper())

    override fun pause() { releaseAll(); call { Zelda2Native.nativeSetPaused(true) } }
    override fun resume() { call { Zelda2Native.nativeSetPaused(false) } }

    override fun writeState(slot: Int, file: File): Boolean {
        file.parentFile?.mkdirs()
        return state(file, save = true)
    }

    override fun readState(slot: Int, file: File): Boolean = state(file, save = false)

    private fun state(file: File, save: Boolean): Boolean =
        try { Zelda2Native.nativeState(file.absolutePath, save) } catch (_: UnsatisfiedLinkError) { false }

    override fun close() {
        releaseAll()
        call { Zelda2Native.nativeSetPaused(true) }   // nothing is written by the game from here on
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 250)
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 500)
    }

    fun releaseAll() {
        held.clear()
        shoulders.clear()
        tokens.values.forEach { main.removeCallbacksAndMessages(it) }
        call { Zelda2Native.nativeReleaseAll() }
    }

    private val downAt = HashMap<Int, Long>()   // SDL button -> uptime of its last press
    private val tokens = HashMap<Int, Any>()    // SDL button -> its delayed release

    private val held = HashMap<Int, MutableSet<Pad>>()   // SDL button -> the pads (or stick directions) holding it
    private val shoulders = mutableSetOf<Pad>()          // L1 / R1 held

    override fun injectButton(pad: Pad, pressed: Boolean) {
        if (pad == Pad.L1 || pad == Pad.R1) {
            if (pressed) shoulders.add(pad) else shoulders.remove(pad)
            call { Zelda2Native.nativePad2(if (shoulders.size == 2) PAD2_SAVE else 0) }
            return
        }
        val b = when (pad) {
            Pad.A -> RecompInput.SOUTH
            Pad.B, Pad.Y -> RecompInput.WEST
            Pad.START, Pad.SELECT, Pad.DPAD_UP, Pad.DPAD_DOWN, Pad.DPAD_LEFT, Pad.DPAD_RIGHT -> RecompInput.button(pad)
            else -> null
        } ?: return
        hold(b, pad, pressed)
    }

    private fun hold(b: Int, source: Pad, pressed: Boolean) {
        val sources = held.getOrPut(b) { mutableSetOf() }
        val was = sources.isNotEmpty()
        if (pressed) sources.add(source) else sources.remove(source)
        if (was == sources.isNotEmpty()) return
        val token = tokens.getOrPut(b) { Any() }
        main.removeCallbacksAndMessages(token)
        if (!was) {
            downAt[b] = SystemClock.uptimeMillis()
            call { Zelda2Native.nativeButton(b, true) }
        } else {
            // the controller is read once per frame: a tap shorter than that would be missed, so its release waits out the rest of MIN_PRESS_MS
            val at = (downAt[b] ?: 0L) + MIN_PRESS_MS
            if (at <= SystemClock.uptimeMillis()) call { Zelda2Native.nativeButton(b, false) }
            else main.postAtTime({ call { Zelda2Native.nativeButton(b, false) } }, token, at)
        }
    }

    override fun injectAxis(pad: Pad, value: Float) {
        val b = when (pad) {
            Pad.LS_UP -> RecompInput.DPAD_UP
            Pad.LS_DOWN -> RecompInput.DPAD_DOWN
            Pad.LS_LEFT -> RecompInput.DPAD_LEFT
            Pad.LS_RIGHT -> RecompInput.DPAD_RIGHT
            else -> return
        }
        hold(b, pad, value >= STICK_THRESHOLD)
    }

    private companion object {
        const val MIN_PRESS_MS = 50L
        const val STICK_THRESHOLD = 0.5f
        const val PAD2_SAVE = 0x80 or 0x08   // A + Up
    }

    private inline fun call(block: () -> Unit) {
        try { block() } catch (_: UnsatisfiedLinkError) { /* native library not loaded yet */ }
    }
}
