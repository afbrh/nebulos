package com.noryan.nebulos.core.corruption

import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.system.Os
import android.util.Log
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import com.noryan.nebulos.api.NebulosCoreHost
import com.noryan.nebulos.api.StagedGameLibrary
import com.noryan.nebulos.api.System
import com.noryan.nebulos.api.ui.UiOptions
import dev.corruption.sdl.SDLActivity
import java.io.File

/**
 * The Metroid Prime 3: Corruption game screen (`:corruption` process): SDL's activity around the recompiled game (libmp3_main.so). Nebulos owns the loading
 * screen, the Back menu, notices, errors and the physical controller (router -> [CorruptionSession] -> the SDL virtual gamepad).
 */
class CorruptionActivity : SDLActivity() {
    private lateinit var session: CorruptionSession
    private var hooks: NebulosCoreHost.Hooks? = null
    private val ui = Handler(Looper.getMainLooper())
    private var rom = ""
    private var problem: String? = null

    /** The game's library is not in the APK: the Mac builder made it from the player's disc ([StagedGameLibrary]). */
    override fun getLibraries(): Array<String> {
        StagedGameLibrary.load(this, CorruptionCore.id, "mp3_main", CorruptionCore.ENGINE_ID, CorruptionCore.GAME_TITLE)?.let { throw UnsatisfiedLinkError(it) }
        return arrayOf()
    }

    /** SDL starts the game from the library [getLibraries] loaded (the app's own private copy). */
    override fun getMainSharedObject(): String = StagedGameLibrary.file(this, CorruptionCore.id, "mp3_main").absolutePath

    override fun getArguments(): Array<String> = arrayOf("--iso", rom)

    override fun onCreate(savedInstanceState: Bundle?) {
        rom = intent.getStringExtra(CorruptionCore.EXTRA_ROM_PATH).orEmpty()
        // Only the Nebulos virtual pad (vendor 0x5243 / product 0x0001) may become a gamepad: real controllers are consumed by Nebulos's InputRouter.
        env("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x5243/0x0001")
        env("SDL_JOYSTICK_HIDAPI", "0")
        env("SDL_ACCELEROMETER_AS_JOYSTICK", "0")
        StagedGameLibrary.refresh(this, CorruptionCore.id, "mp3_main", CorruptionCore.ENGINE_ID)     // takes in the staged Mii database too
        try {
            env("MP3_BASE_DIR", CorruptionFiles.prepare(this).absolutePath)
            com.noryan.nebulos.api.save.SaveRoot.adopt(intent)
            val save = CorruptionFiles.saveRoot(this)
            env("MP3_NAND_ROOT", save.absolutePath)
            CorruptionFiles.seedMii(this, save)
        } catch (t: Throwable) {
            Log.e(TAG, "preparing the data files", t)
            problem = "The game's data files could not be set up: ${t.message}"
        }
        if (!File(rom).isFile) problem = "The disc image was not found: $rom"
        super.onCreate(savedInstanceState)
        immersive()
        session = CorruptionSession(this, CorruptionCore.STATE_UNAVAILABLE_REASON)
        val h = NebulosCoreHost.install(this, session, System.WII, UiOptions(title = intent.getStringExtra("nebulos.title") ?: CorruptionCore.GAME_TITLE, loadingTimeoutMs = 15 * 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        h.setTargetFps(60)
        problem?.let { h.error(CorruptionCore.GAME_TITLE, it, fatal = true); return }
        h.setLoadingText("Starting Metroid Prime 3: Corruption")
        try { CorruptionPad.nativeStart() } catch (t: Throwable) { Log.e(TAG, "virtual pad: $t") }
        ui.post { h.onGameReadyAfterPicture(settleMs = 1500) }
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
        return true // no raw key ever reaches SDL: controller input arrives through the virtual pad only
    }

    override fun dispatchGenericMotionEvent(ev: MotionEvent): Boolean {
        if (hooks?.dispatchMotion(ev) == true) return true
        if (ev.source and (InputDevice.SOURCE_JOYSTICK or InputDevice.SOURCE_GAMEPAD or InputDevice.SOURCE_DPAD) != 0) return true
        return super.dispatchGenericMotionEvent(ev)
    }

    override fun onPause() {
        hooks?.onPause()
        runCatching { CorruptionPad.nativeReleaseAll() }
        super.onPause()
    }

    override fun onDestroy() {
        hooks?.onDestroy()
        super.onDestroy()
        // The game owns global state, threads and a fixed address range: a fresh process on each launch.
        android.os.Process.killProcess(android.os.Process.myPid())
    }

    private companion object { const val TAG = "CorruptionActivity" }
}
