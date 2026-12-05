package com.noryan.nebulos.core.melee

import android.os.Bundle
import android.system.Os
import android.util.Log
import java.io.File
import android.os.Handler
import android.os.Looper
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import org.meleesdl.app.SDLActivity
import com.noryan.nebulos.api.NebulosCoreHost
import com.noryan.nebulos.api.StagedGameLibrary
import com.noryan.nebulos.api.System
import com.noryan.nebulos.api.ui.UiOptions

/**
 * The Melee game screen (`:melee` process): SDL's activity running the Source Port's host (libmelee_main.so: SDL_main). The host maps the console's memory below 4 GB, loads the
 * game library (StagedGameLibrary: made by the Accreator) with its own ELF loader, draws with OpenGL ES 3.2 and plays through SDL. Controllers: SDL's game controller API.
 */
class MeleeActivity : SDLActivity() {
    private lateinit var session: MeleeSession
    private var hooks: NebulosCoreHost.Hooks? = null
    private val ui = Handler(Looper.getMainLooper())

    override fun getLibraries(): Array<String> = arrayOf("SDL2melee", "melee_main")

    override fun onCreate(savedInstanceState: Bundle?) {
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        prepareEnvironment()
        super.onCreate(savedInstanceState)
        if (mBrokenLibraries) return
        session = MeleeSession(this, MeleeCore.STATE_UNAVAILABLE_REASON)
        val h = NebulosCoreHost.install(this, session, System.GAMECUBE, UiOptions(title = intent.getStringExtra("nebulos.title") ?: MeleeCore.GAME_TITLE, loadingTimeoutMs = 3 * 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        session.start()
        h.setLoadingText("Starting Super Smash Bros. Melee")
        h.setTargetFps(60)
        ui.post { h.onGameReadyAfterPicture(settleMs = 1500) }
    }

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
        super.onPause()
    }

    override fun onDestroy() {
        hooks?.onDestroy()
        super.onDestroy()
        // The game owns global heaps and a fixed address window: a fresh process on each launch.
        android.os.Process.killProcess(android.os.Process.myPid())
    }

    private fun prepareEnvironment() {
        runCatching {
            Os.setenv("MELEE_SHADER_CACHE", File(cacheDir, "melee-shaders").also { it.mkdirs() }.absolutePath, true)
            val coef = File(filesDir, "melee/Sys/GC/dsp_coef.bin")
            if (!coef.isFile) { coef.parentFile?.mkdirs(); assets.open("dsp_coef.bin").use { i -> coef.outputStream().use { o -> i.copyTo(o) } } }
            Os.setenv("MELEE_DSP_COEF", coef.absolutePath, true)
            // Only the Nebulos virtual pad (vendor 0x5243 / product 0x0001) may become a controller: the real ones are consumed by Nebulos's InputRouter.
            Os.setenv("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x5243/0x0001", true)
            Os.setenv("SDL_JOYSTICK_HIDAPI", "0", true)
            Os.setenv("SDL_ACCELEROMETER_AS_JOYSTICK", "0", true)
        }.onFailure { Log.e(TAG, "environment: $it") }
    }

    /** SDL's thread, before the game starts (the host's main). */
    override fun getArguments(): Array<String> {
        val rom = intent.getStringExtra(MeleeCore.EXTRA_ROM_PATH).orEmpty()
        val problem = StagedGameLibrary.check(this, "melee", MeleeCore.LIBRARY_NAME, MeleeCore.ENGINE_ID, MeleeCore.GAME_TITLE)
        val lib = StagedGameLibrary.file(this, "melee", MeleeCore.LIBRARY_NAME)
        val cards = File(filesDir, "melee/card").also { it.mkdirs() }
        val log = File(filesDir, "melee/melee.log")
        if (problem != null) Log.e(TAG, problem)
        return arrayOf("--iso", rom, "--game-library", lib.absolutePath, "--card-dir", cards.absolutePath, "--log-file", log.absolutePath, "--no-gc-adapter")
    }

    private companion object { const val TAG = "MeleeActivity" }
}
