package com.noryan.nebulos.core.nsmbw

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
import java.io.File
import java.util.concurrent.CountDownLatch

/**
 * The New Super Mario Bros. Wii game screen (`:nsmbw` process): the recompiled game as an SDL3 program. Nebulos owns the loading screen, the Back menu, notices and
 * errors ([NebulosCoreHost]) and the physical controller (router -> [RecompSession] -> the SDL virtual pad).
 * Start order: SDL's thread asks [getArguments] before it starts the game; that call waits until [prepare] (own thread) has extracted the disc the first time.
 */
class NsmbwActivity : SDLActivity() {
    private lateinit var session: RecompSession
    private var hooks: NebulosCoreHost.Hooks? = null
    private val ui = Handler(Looper.getMainLooper())
    private val ready = CountDownLatch(1)

    /** The game and SDL3 are one library. */
    override fun getLibraries(): Array<String> = arrayOf("nsmbw_main")

    override fun onCreate(savedInstanceState: Bundle?) {
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        // Only the Nebulos virtual pad (vendor 0x5243 / product 0x0001) may become a game controller
        env("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x5243/0x0001")
        env("SDL_JOYSTICK_HIDAPI", "0")
        env("SDL_ACCELEROMETER_AS_JOYSTICK", "0")
        env("SDL_ANDROID_TRAP_BACK_BUTTON", "1")
        SaveRoot.adopt(intent)
        // the runtime reads Config.toml when its library loads (inside super.onCreate): the folder, the environment and the file come first
        val early = NsmbwFiles.early(applicationContext)
        env("NSMBW_EXE_DIR", early.exe.absolutePath)
        env("XDG_DATA_HOME", early.dataHome.absolutePath)
        env("HOME", early.dataHome.absolutePath)
        getExternalFilesDir(null)?.let { d -> File(d, "nsmbw_stacks").takeIf { it.isFile }?.let { env("NSMBW_STACKS", it.readText().trim()) } }   // test hook: dump all threads after N seconds
        super.onCreate(savedInstanceState)
        if (mBrokenLibraries) return
        immersive()
        val rom = intent.getStringExtra(NsmbwCore.EXTRA_ROM_PATH).orEmpty()
        session = RecompSession(this, NsmbwCore.STATE_UNAVAILABLE_REASON)
        val h = NebulosCoreHost.install(this, session, System.WII, UiOptions(title = intent.getStringExtra("nebulos.title") ?: NsmbwCore.GAME_TITLE, loadingTimeoutMs = 10 * 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        h.setTargetFps(60)
        h.setLoadingText("Starting New Super Mario Bros. Wii")
        try { RecompPad.nativeStart() } catch (t: Throwable) { Log.e(TAG, "virtual pad: $t") }
        Thread({ prepare(h, rom) }, "nsmbw-prepare").start()
    }

    /** Off the main thread: first launch extracts the disc, then SDL's thread is released. */
    private fun prepare(h: NebulosCoreHost.Hooks, rom: String) {
        try {
            val g = NsmbwFiles.prepare(applicationContext, File(rom)) { f, text -> ui.post { h.setLoadingProgress(f, text) } }
            ui.post { h.setLoadingText("Starting New Super Mario Bros. Wii") }
            ready.countDown()
            ui.post { h.onGameReadyAfterPicture(settleMs = 500) }
        } catch (f: NsmbwFiles.Failure) {
            Log.e(TAG, "prepare: ${f.message}")
            ui.post { h.error(NsmbwCore.GAME_TITLE, f.message ?: "Could not prepare the game.", fatal = true) }
        } catch (t: Throwable) {
            Log.e(TAG, "prepare failed", t)
            ui.post { h.error(NsmbwCore.GAME_TITLE, "Could not prepare the game: ${t.message ?: t}", fatal = true) }
        }
    }

    /** SDL's thread, before the game starts: waits for [prepare]. */
    override fun getArguments(): Array<String> {
        ready.await()
        return arrayOf()
    }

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

    private companion object { const val TAG = "NsmbwActivity" }
}
