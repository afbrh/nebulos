package com.noryan.nebulos.recomp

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
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.api.ui.UiOptions
import com.noryan.recompsdl.RecompPad
import com.noryan.recompsdl.SDLActivity
import java.io.File
import java.security.MessageDigest
import java.util.concurrent.CountDownLatch

/**
 * The game screen of a GBA Metroid port core: the port's SDL3 game (lib<coreId>_main.so, SDL3 linked in). Nebulos owns the loading screen, the Back
 * menu, notices and errors ([NebulosCoreHost]) and the physical controller (router -> [GbaPortSession] -> the SDL virtual gamepad). The game's own
 * folder is `files/<coreId>` (settings.ini, a private copy of the ROM); its `saves` folder (the cartridge save) lives in `_Nebulos/<coreId>-core`.
 * The port's own options menu opens with Select+Start.
 */
abstract class GbaPortActivity : SDLActivity() {
    protected abstract val coreId: String
    protected abstract val gameTitle: String
    protected abstract val romSha1: String
    protected abstract val romPathExtra: String
    /** The engine id the Mac builder stamps on the library it builds ([StagedGameLibrary]). */
    protected abstract val engineId: String

    private lateinit var session: GbaPortSession
    private var hooks: NebulosCoreHost.Hooks? = null
    private val ui = Handler(Looper.getMainLooper())
    private val ready = CountDownLatch(1)
    private var rom = ""

    /** SDL3 is inside the game's library, which the APK does not carry: the Mac builder made it ([StagedGameLibrary]). */
    override fun getLibraries(): Array<String> {
        StagedGameLibrary.load(this, coreId, "${coreId}_main", engineId, gameTitle)?.let { throw UnsatisfiedLinkError(it) }
        return arrayOf()
    }

    /** SDL starts the game from the library [getLibraries] loaded (the app's own private copy, not the native library folder). */
    override fun getMainSharedObject(): String = StagedGameLibrary.file(this, coreId, "${coreId}_main").absolutePath

    override fun onCreate(savedInstanceState: Bundle?) {
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        // Only the Nebulos virtual pad (vendor 0x5243 / product 0x0001) may become a gamepad: real controllers are consumed by Nebulos's InputRouter.
        env("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x5243/0x0001")
        env("SDL_JOYSTICK_HIDAPI", "0")
        env("SDL_ACCELEROMETER_AS_JOYSTICK", "0")
        SaveRoot.adopt(intent)
        val data = File(filesDir, coreId).also { it.mkdirs() }
        if (RecompSaveData.link(this, coreId, data, sub = "saves", linkName = "saves") == null) {
            Log.w(TAG, "saves link failed: saves stay in files/$coreId/saves")
            File(data, "saves").mkdirs()
        }
        env("NEBULOS_DATA_DIR", data.absolutePath)
        super.onCreate(savedInstanceState)
        if (mBrokenLibraries) return
        immersive()
        rom = intent.getStringExtra(romPathExtra).orEmpty()
        session = GbaPortSession(this, applicationContext, coreId, rom)
        val h = NebulosCoreHost.install(this, session, System.GBA, UiOptions(title = intent.getStringExtra("nebulos.title") ?: gameTitle))
        hooks = h
        h.setTargetFps(60)
        h.setLoadingText("Starting $gameTitle")
        try { RecompPad.nativeStart() } catch (t: Throwable) { Log.e(TAG, "virtual pad: $t") }
        Thread({ check(h) }, "$coreId-check").start()
    }

    /** Off the main thread: the ROM must be the release the port was made from. On failure SDL's thread stays parked in [getArguments]. */
    private fun check(h: NebulosCoreHost.Hooks) {
        fun fail(msg: String) { ui.post { h.error(gameTitle, msg, fatal = true) } }
        try {
            val f = File(rom)
            if (!f.isFile) return fail("The ROM was not found: $rom")
            val sha = MessageDigest.getInstance("SHA-1").digest(f.readBytes()).joinToString("") { "%02x".format(it) }
            if (sha != romSha1) return fail("This is not the supported ROM.\n\nThe native port needs the US release. Choose another engine for this game to play other versions.\n\nThis file: SHA-1 $sha")
            ready.countDown()
            ui.post { h.onGameReadyAfterPicture(settleMs = 300) }
        } catch (t: Throwable) {
            Log.e(TAG, "start check failed", t)
            fail("Could not start the game: ${t.message ?: t}")
        }
    }

    /** SDL's thread, before the game starts. */
    override fun getArguments(): Array<String> {
        ready.await()
        return arrayOf(rom)
    }

    private fun immersive() {
        window.attributes = window.attributes.also { it.layoutInDisplayCutoutMode = android.view.WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS }
        window.insetsController?.let {
            it.systemBarsBehavior = android.view.WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            it.hide(android.view.WindowInsets.Type.systemBars())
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
        if (::session.isInitialized) session.releaseAll()
        super.onPause()
    }

    override fun onDestroy() {
        hooks?.onDestroy()
        super.onDestroy()
        // The game owns global state: a fresh process on each launch.
        android.os.Process.killProcess(android.os.Process.myPid())
    }

    private companion object { const val TAG = "GbaPortActivity" }
}
