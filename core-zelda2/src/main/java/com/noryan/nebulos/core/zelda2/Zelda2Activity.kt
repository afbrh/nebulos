package com.noryan.nebulos.core.zelda2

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
import com.noryan.nebulos.core.zelda2.sdl.SDLActivity
import java.io.File
import java.util.concurrent.CountDownLatch

/**
 * The Zelda II game screen (`:zelda2` process): the cycle runtime's SDL2 program. Nebulos owns the loading screen, the Back menu, notices and errors
 * ([NebulosCoreHost]) and the physical controller (router -> [Zelda2Session] -> the SDL virtual controller). The game folder is `files/zelda2`; its
 * `saves` folder (the cartridge save) lives in `_Nebulos/zelda2-core`.
 *
 * Start order: SDL's thread asks [getArguments] before it starts the game; that call waits until [prepare] (own thread) has checked the ROM and, on the
 * first launch, built the game from it.
 */
class Zelda2Activity : SDLActivity() {
    private lateinit var session: Zelda2Session
    private var hooks: NebulosCoreHost.Hooks? = null
    private val ui = Handler(Looper.getMainLooper())
    private val ready = CountDownLatch(1)
    @Volatile private var game: Zelda2Files.Game? = null

    /** SDL2 is part of the game's library. */
    override fun getLibraries(): Array<String> = arrayOf("zelda2_main")

    override fun onCreate(savedInstanceState: Bundle?) {
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        // Only the Nebulos virtual pad (vendor 0x5243 / product 0x0001) may become a game controller: real controllers are consumed by Nebulos's InputRouter.
        env("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x5243/0x0001")
        env("SDL_JOYSTICK_HIDAPI", "0")
        env("SDL_ACCELEROMETER_AS_JOYSTICK", "0")
        env("SDL_ANDROID_TRAP_BACK_BUTTON", "1")
        env("SDL_IOS_ORIENTATIONS", "LandscapeLeft LandscapeRight")   // SDL would otherwise rotate the game with the device
        SaveRoot.adopt(intent)
        val data = Zelda2Files.dataDir(this)
        super.onCreate(savedInstanceState)
        if (mBrokenLibraries) return
        immersive()
        val rom = intent.getStringExtra(Zelda2Core.EXTRA_ROM_PATH).orEmpty()
        session = Zelda2Session(this, applicationContext, rom)
        val title = intent.getStringExtra("nebulos.title") ?: Zelda2Core.GAME_TITLE
        val h = NebulosCoreHost.install(this, session, System.NES, UiOptions(title = title, loadingTimeoutMs = 60_000L))
        hooks = h
        h.setTargetFps(60)
        h.setLoadingText("Starting $title")
        try { Zelda2Native.nativeSetFolder(data.absolutePath); Zelda2Native.nativeStart() } catch (t: Throwable) { Log.e(TAG, "virtual pad: $t") }
        Thread({ prepare(h, rom, title) }, "zelda2-prepare").start()
    }

    /** Off the main thread: check the ROM, set up the folders and build the game if needed, then release SDL's thread. */
    private fun prepare(h: NebulosCoreHost.Hooks, rom: String, title: String) {
        // on failure SDL's thread stays parked in getArguments: the game never starts
        fun fail(msg: String) { ui.post { h.error(title, msg, fatal = true) } }
        try {
            java.lang.System.loadLibrary("zelda2build")
            val g = Zelda2Files.prepare(this, File(rom)) { ui.post { h.setLoadingText("First launch: building $title from your ROM") } }
            env("NEBULOS_ZELDA2_MODULE", g.module.absolutePath)
            game = g
            ready.countDown()
            ui.post {
                h.onGameReadyAfterPicture(settleMs = 300)
                ui.postDelayed({ h.notice("Save and quit: press Start, then L1 + R1", 5000L) }, 2500)
            }
        } catch (f: Zelda2Files.Failure) {
            Log.e(TAG, "prepare: ${f.message}")
            fail(f.message ?: "Could not prepare the game.")
        } catch (t: Throwable) {
            Log.e(TAG, "prepare failed", t)
            fail("Could not prepare the game: ${t.message ?: t}")
        }
    }

    /** SDL's thread, before the game starts: waits for [prepare]. */
    override fun getArguments(): Array<String> {
        ready.await()
        val g = game!!
        return arrayOf(g.rom.absolutePath, "--config", File(g.data, Zelda2Files.INI).absolutePath, "--save-file", g.save.absolutePath,
            "--mods-root", File(g.data, "mods").also { it.mkdirs() }.absolutePath)   // else the runtime looks beside "its executable" (/system/bin)
    }

    /** The system bars away (the game uses the whole screen); a swipe from the edge shows them for a moment. */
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
        return true // no raw key ever reaches SDL: controller input arrives through the virtual controller only
    }

    override fun dispatchGenericMotionEvent(ev: MotionEvent): Boolean {
        if (hooks?.dispatchMotion(ev) == true) return true
        if (ev.source and (InputDevice.SOURCE_JOYSTICK or InputDevice.SOURCE_GAMEPAD or InputDevice.SOURCE_DPAD) != 0) return true
        return super.dispatchGenericMotionEvent(ev)
    }

    override fun onPause() {
        hooks?.onPause()
        if (::session.isInitialized) session.releaseAll()
        super.onPause()
    }

    override fun onDestroy() {
        hooks?.onDestroy()
        super.onDestroy()
        // The game owns global state: a fresh process on each launch.
        android.os.Process.killProcess(android.os.Process.myPid())
    }

    private companion object {
        const val TAG = "Zelda2Activity"
    }
}
