package com.noryan.nebulos.core.tww

import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.system.Os
import android.util.Log
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import com.noryan.nebulos.api.NebulosCoreHost
import com.noryan.nebulos.api.System
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.api.ui.UiOptions
import com.noryan.nebulos.recomp.RecompSession
import com.noryan.recompsdl.RecompPad
import com.noryan.recompsdl.SDLActivity

/**
 * The Wind Waker game screen (`:tww` process): the decompilation port as an SDL3 program. Nebulos owns the loading screen, the Back menu and the physical controller
 * (router -> [RecompSession] -> the SDL virtual pad). The game reads the disc image in place: its path is the program's only argument.
 */
class TwwActivity : SDLActivity() {
    private lateinit var session: RecompSession
    private var hooks: NebulosCoreHost.Hooks? = null
    private val ui = Handler(Looper.getMainLooper())
    private var rom = ""

    override fun getLibraries(): Array<String> = arrayOf("wwpc_main")

    override fun onCreate(savedInstanceState: Bundle?) {
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        // Only the Nebulos virtual pad (vendor 0x5243 / product 0x0001) may become a game controller
        env("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x5243/0x0001")
        env("SDL_JOYSTICK_HIDAPI", "0")
        env("SDL_ACCELEROMETER_AS_JOYSTICK", "0")
        env("SDL_ANDROID_TRAP_BACK_BUTTON", "1")
        SaveRoot.adopt(intent)
        // test hook: getExternalFilesDir/tww_env.txt holds KEY=VALUE lines (WWPC_* switches of the game)
        getExternalFilesDir(null)?.let { java.io.File(it, "tww_env.txt") }?.takeIf { it.isFile }?.readLines()?.forEach { l ->
            l.split("=", limit = 2).takeIf { it.size == 2 && it[0].isNotBlank() }?.let { (k, v) -> env(k.trim(), v.trim()) }
        }
        rom = intent.getStringExtra(TwwCore.EXTRA_ROM_PATH).orEmpty()
        super.onCreate(savedInstanceState)
        if (mBrokenLibraries) return
        immersive()
        session = RecompSession(this, TwwCore.STATE_UNAVAILABLE_REASON)
        val h = NebulosCoreHost.install(this, session, System.GAMECUBE, UiOptions(title = intent.getStringExtra("nebulos.title") ?: TwwCore.GAME_TITLE, loadingTimeoutMs = 5 * 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        h.setTargetFps(30)
        h.setLoadingText("Starting The Wind Waker")
        try { RecompPad.nativeStart() } catch (t: Throwable) { Log.e(TAG, "virtual pad: $t") }
        ui.postDelayed({ h.onGameReadyAfterPicture(settleMs = 500) }, 1500)
    }

    /** SDL's thread, before the game starts: the disc image is the one argument (`mDoMain_pcInit` takes the first non-option argument). */
    override fun getArguments(): Array<String> = arrayOf(rom)

    private fun immersive() {
        window.attributes = window.attributes.also { it.layoutInDisplayCutoutMode = android.view.WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS }
        androidx.core.view.WindowCompat.setDecorFitsSystemWindows(window, false)
        androidx.core.view.WindowInsetsControllerCompat(window, window.decorView).apply {
            systemBarsBehavior = androidx.core.view.WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            hide(androidx.core.view.WindowInsetsCompat.Type.systemBars())
        }
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) immersive()
    }

    private fun env(k: String, v: String) { runCatching { Os.setenv(k, v, true) }.onFailure { Log.e(TAG, "setenv $k failed: $it") } }

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        if (hooks?.dispatchKey(event) == true) return true
        if (event.keyCode == KeyEvent.KEYCODE_BACK) return true
        when (event.keyCode) {
            KeyEvent.KEYCODE_VOLUME_UP, KeyEvent.KEYCODE_VOLUME_DOWN, KeyEvent.KEYCODE_VOLUME_MUTE -> return super.dispatchKeyEvent(event)
        }
        return true // controller input arrives through the virtual controller only
    }

    override fun dispatchGenericMotionEvent(ev: MotionEvent): Boolean {
        if (hooks?.dispatchMotion(ev) == true) return true
        if (ev.source and (InputDevice.SOURCE_JOYSTICK or InputDevice.SOURCE_GAMEPAD or InputDevice.SOURCE_DPAD) != 0) return true
        return super.dispatchGenericMotionEvent(ev)
    }

    override fun onPause() {
        hooks?.onPause()
        super.onPause()
    }

    override fun onDestroy() {
        hooks?.onDestroy()
        super.onDestroy()
        // The game owns global state: a fresh process on each launch.
        android.os.Process.killProcess(android.os.Process.myPid())
    }

    private companion object { const val TAG = "TwwActivity" }
}
