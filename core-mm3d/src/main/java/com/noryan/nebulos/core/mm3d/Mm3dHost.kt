package com.noryan.nebulos.core.mm3d

import android.app.Activity
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.Process
import android.os.SystemClock
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import androidx.activity.OnBackPressedCallback
import androidx.appcompat.view.WindowCallbackWrapper
import com.noryan.nebulos.api.NebulosCoreHost
import com.noryan.nebulos.api.System
import org.citra.citra_emu.NativeLibrary
import org.citra.citra_emu.activities.EmulationActivity
import java.io.File

/** Per-process (`:mm3d`) glue between the fork's EmulationActivity and the shared Nebulos menu/input. */
object Mm3dHost {
    @Volatile var closing = false
    private var session: Mm3dSession? = null
    private var hooks: NebulosCoreHost.Hooks? = null
    private var backGuard: OnBackPressedCallback? = null

    fun closeMenu() { hooks?.menu?.close() }

    fun attach(a: EmulationActivity) {
        if (a.isFinishing) return
        closing = false
        val s = Mm3dSession(a).also { session = it }
        val h = NebulosCoreHost.install(a, s, System.N3DS).also { hooks = it }

        // The fork has no "first frame" callback to hand over: the game is ready shortly after the emulator thread runs.
        Thread {
            val end = SystemClock.uptimeMillis() + 60_000
            while (!a.isFinishing && SystemClock.uptimeMillis() < end && !NativeLibrary.isRunning()) Thread.sleep(100)
            if (NativeLibrary.isRunning()) {
                Thread.sleep(1500)
                h.onGameReadyAfterPicture(isCurrent = { hooks === h })
            }
        }.start()

        if (File(a.getExternalFilesDir(null), "perflog").exists()) Thread {
            while (!a.isFinishing) {
                runCatching {
                    val p = NativeLibrary.getPerfStats()
                    android.util.Log.i("RCPerf", String.format("sys=%.1f fps=%.1f speed=%.0f%% frame=%.1fms", p[0], p[1], p[2] * 100, p[3] * 1000))
                }
                Thread.sleep(1000)
            }
        }.start()

        val orig = a.window.callback
        a.window.callback = object : WindowCallbackWrapper(orig) {
            override fun dispatchKeyEvent(e: KeyEvent): Boolean {
                if (h.dispatchKey(e)) return true
                if (e.keyCode == KeyEvent.KEYCODE_BACK) return true // the host handles Back (never the fork's own settings)
                if (e.source and (InputDevice.SOURCE_GAMEPAD or InputDevice.SOURCE_DPAD) != 0) return true
                return super.dispatchKeyEvent(e)
            }

            override fun dispatchGenericMotionEvent(e: MotionEvent): Boolean {
                if (h.dispatchMotion(e)) return true
                if (e.source and InputDevice.SOURCE_JOYSTICK != 0) return true
                return super.dispatchGenericMotionEvent(e)
            }
        }
    }

    /** After every resume: gesture-back toggles the Nebulos menu; keep the pause if the menu is open. */
    fun resumed(a: EmulationActivity) {
        if (backGuard == null) {
            backGuard = object : OnBackPressedCallback(true) {
                override fun handleOnBackPressed() {
                    hooks?.menu?.let { if (it.isOpen) it.model.nav(com.noryan.nebulos.api.menu.MenuNav.BACK) else it.open() }
                }
            }.also { a.onBackPressedDispatcher.addCallback(a, it) }
        }
        if (hooks?.menu?.isOpen == true) NativeLibrary.pauseEmulation()
    }

    fun detach(a: EmulationActivity) {
        hooks?.onDestroy(); hooks = null; session = null; backGuard = null
        if (a.isFinishing) {
            // Let the emulator flush its save files, then end the process (the native side is not restartable).
            Thread {
                val end = SystemClock.uptimeMillis() + 3000
                while (NativeLibrary.isRunning() && SystemClock.uptimeMillis() < end) Thread.sleep(50)
                val flushEnd = SystemClock.uptimeMillis() + 5000
                while (!runCatching { NativeLibrary.isEmulationFinished() }.getOrDefault(true) &&
                    SystemClock.uptimeMillis() < flushEnd) Thread.sleep(50)
                Handler(Looper.getMainLooper()).postDelayed({ Process.killProcess(Process.myPid()) }, 250)
            }.start()
        }
    }
}
