package com.noryan.nebulos.core.metroid1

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
 * [com.noryan.nebulos.api.CoreSession] of Metroid core (own process). The game is paused while the menu is open; save states are the
 * runtime's snapshots, kept in the shared Nebulos state folder. Input: canonical pads -> the one SDL virtual controller, chosen by the runtime's default
 * bindings (SDL A = NES A, SDL X = NES B): Nebulos A = A (sword), B and Y = B (item); the left stick works as the D-pad.
 */
class Metroid1Session(private val activity: Activity, context: Context, romPath: String) : CoreSessionBase(context, "metroid1", romPath) {
    private val main = Handler(Looper.getMainLooper())

    override fun pause() { releaseAll(); call { Metroid1Native.nativeSetPaused(true) } }
    override fun resume() { call { Metroid1Native.nativeSetPaused(false) } }

    override fun writeState(slot: Int, file: File): Boolean {
        file.parentFile?.mkdirs()
        return state(file, save = true)
    }

    override fun readState(slot: Int, file: File): Boolean = state(file, save = false)

    private fun state(file: File, save: Boolean): Boolean =
        try { Metroid1Native.nativeState(file.absolutePath, save) } catch (_: UnsatisfiedLinkError) { false }

    override fun close() {
        releaseAll()
        call { Metroid1Native.nativeSetPaused(true) }   // nothing is written by the game from here on
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 250)
        main.postDelayed({ Process.killProcess(Process.myPid()) }, 500)
    }

    fun releaseAll() {
        held.clear()
        tokens.values.forEach { main.removeCallbacksAndMessages(it) }
        call { Metroid1Native.nativeReleaseAll() }
    }

    private val downAt = HashMap<Int, Long>()   // SDL button -> uptime of its last press
    private val tokens = HashMap<Int, Any>()    // SDL button -> its delayed release

    private val held = HashMap<Int, MutableSet<Pad>>()   // SDL button -> the pads (or stick directions) holding it

    override fun injectButton(pad: Pad, pressed: Boolean) {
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
            call { Metroid1Native.nativeButton(b, true) }
        } else {
            // the controller is read once per frame: a tap shorter than that would be missed, so its release waits out the rest of MIN_PRESS_MS
            val at = (downAt[b] ?: 0L) + MIN_PRESS_MS
            if (at <= SystemClock.uptimeMillis()) call { Metroid1Native.nativeButton(b, false) }
            else main.postAtTime({ call { Metroid1Native.nativeButton(b, false) } }, token, at)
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
    }

    private inline fun call(block: () -> Unit) {
        try { block() } catch (_: UnsatisfiedLinkError) { /* native library not loaded yet */ }
    }
}
