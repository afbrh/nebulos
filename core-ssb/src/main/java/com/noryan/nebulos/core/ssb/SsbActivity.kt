package com.noryan.nebulos.core.ssb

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
import com.noryan.nebulos.core.ssb.sdl.SDLActivity
import com.noryan.nebulos.recomp.RecompSaveData
import java.io.File
import java.util.concurrent.CountDownLatch

/**
 * The Super Smash Bros. game screen (`:ssb` process): BattleShip's SDL2 activity. Nebulos owns the loading screen (with the first-launch extraction progress), the Back menu, notices and
 * errors ([NebulosCoreHost]) and the physical controller (router -> [SsbSession] -> the SDL virtual controller). The game data folder is `files/ssb`; saves live in `_Nebulos/ssb-core`.
 *
 * Start order: SDL's thread asks [getArguments] before it starts the game; that call waits until [prepare] (own thread) has unpacked the bundled recipes, checked the ROM hash and, the first
 * time, run the Torch extraction in the `:ssbx` process. The loading screen shows that progress.
 */
class SsbActivity : SDLActivity() {
    private lateinit var session: SsbSession
    private var hooks: NebulosCoreHost.Hooks? = null
    private val ui = Handler(Looper.getMainLooper())
    private val ready = CountDownLatch(1)
    @Volatile private var failed = false

    /** libssb_main.so holds the game's decompiled code, so the APK does not carry it: the Mac builder makes it ([StagedGameLibrary]). SDL2 is the app's own. */
    override fun getLibraries(): Array<String> {
        StagedGameLibrary.load(this, SsbCore.id, "ssb_main", SsbCore.ENGINE_ID, SsbCore.GAME_TITLE)?.let { throw UnsatisfiedLinkError(it) }
        return arrayOf("SDL2_ssb")
    }

    override fun getMainSharedObject(): String = StagedGameLibrary.file(this, SsbCore.id, "ssb_main").absolutePath

    override fun onCreate(savedInstanceState: Bundle?) {
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        // Only the virtual pad (vendor 0x045e / product 0x028e) may become a game controller: real controllers are consumed by Nebulos's InputRouter.
        env("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x045e/0x028e")   // BattleShip's own virtual pad (Xbox 360 signature)
        env("SDL_JOYSTICK_HIDAPI", "0")
        env("SDL_ACCELEROMETER_AS_JOYSTICK", "0")
        env("SDL_ANDROID_TRAP_BACK_BUTTON", "1")
        env("SDL_IOS_ORIENTATIONS", "LandscapeLeft LandscapeRight")   // SDL would otherwise rotate the game with the device
        SaveRoot.adopt(intent)
        val data = SsbFiles.dataDir(this)
        val saves = RecompSaveData.link(this, "ssb", data, sub = "saves", linkName = "saves")   // the saves live in the _Nebulos folder
        env("SHIP_HOME", data.absolutePath)      // libultraship's app folder (patched for Android): config, f3d.o2r, BattleShip.o2r, saves
        super.onCreate(savedInstanceState)
        if (mBrokenLibraries) return
        immersive()
        session = SsbSession(this, SsbCore.STATE_UNAVAILABLE_REASON)
        val h = NebulosCoreHost.install(this, session, System.N64, UiOptions(title = intent.getStringExtra("nebulos.title") ?: SsbCore.GAME_TITLE, loadingTimeoutMs = 15 * 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        h.setTargetFps(60)
        h.setLoadingText("Starting Super Smash Bros.")
                val rom = intent.getStringExtra(SsbCore.EXTRA_ROM_PATH).orEmpty()
        if (saves == null) Log.w(TAG, "saves link failed: saves stay in files/ssb/saves")
        Thread({ prepare(h, rom) }, "ssb-prepare").start()
    }

    /** Off the main thread: bundled files -> ROM check -> (first launch) extraction -> release SDL's thread. */
    private fun prepare(h: NebulosCoreHost.Hooks, rom: String) {
        fun fail(msg: String) {
            failed = true
            ui.post { h.error(SsbCore.GAME_TITLE, msg, fatal = true) }
            // SDL's thread stays parked in getArguments: the game never starts
        }
        try {
            SsbFiles.stageBundled(this)?.let { return fail(it) }
            if (!SsbFiles.isExtracted(this)) {
                val romFile = File(rom)
                if (!romFile.isFile) return fail("The ROM was not found: $rom")
                ui.post { h.setLoadingProgress(0f, "Checking the ROM") }
                val sha = SsbFiles.sha1(romFile)
                if (sha !in SsbFiles.SUPPORTED_ROMS) {
                    return fail("That is not a supported Super Smash Bros. ROM.\n\nSupported: " + SsbFiles.SUPPORTED_ROMS.values.joinToString(", ") + " (big-endian .z64).\n\nSHA-1 of this file: $sha")
                }
                val t0 = android.os.SystemClock.elapsedRealtime()
                ui.post { h.setLoadingProgress(0.1f, "First launch: converting the ROM (one time only)") }
                SsbNative.loadTorch()
                val data = SsbFiles.dataDir(this)
                val ticker = Thread({
                    try { while (true) { Thread.sleep(500); val s = (android.os.SystemClock.elapsedRealtime() - t0) / 1000; ui.post { h.setLoadingProgress(0.5f, "First launch: converting the ROM (one time only), ${s}s") } } } catch (_: InterruptedException) {}
                }, "ssb-ticker").also { it.isDaemon = true; it.start() }
                val code = try { SsbNative.extractO2R(romFile.absolutePath, data.absolutePath, data.absolutePath) } finally { ticker.interrupt() }
                val secs = (android.os.SystemClock.elapsedRealtime() - t0) / 1000
                Log.i(TAG, "extraction: result $code after ${secs}s")
                if (code != 0) return fail("Converting the ROM failed (code $code).")
                if (SsbFiles.archive(this).length() == 0L) return fail("The ROM conversion produced no asset archive.")
                SsbFiles.markExtracted(this)
            }
            ui.post { h.setLoadingText("Starting Super Smash Bros.") }
            ready.countDown()
            ui.post { h.onGameReadyAfterPicture(settleMs = 1500) }
        } catch (t: Throwable) {
            Log.e(TAG, "prepare failed", t)
            fail("Could not prepare the game: ${t.message ?: t}")
        }
    }

    /** SDL's thread, before the game starts: waits for [prepare]. The game reads its data folder and saves folder from the environment set in onCreate. */
    override fun getArguments(): Array<String> {
        ready.await()
        return arrayOf()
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

    /** No touch input reaches the game (the engine's own touch overlay is off and a stray touch must not move anything). */
    override fun dispatchTouchEvent(ev: MotionEvent): Boolean = super.dispatchTouchEvent(ev)

    override fun onPause() {
        hooks?.onPause()
        runCatching { session.releaseAll() }
        super.onPause()
    }

    override fun onDestroy() {
        hooks?.onDestroy()
        super.onDestroy()
        // The engine owns global state and threads: a fresh process on each launch.
        android.os.Process.killProcess(android.os.Process.myPid())
    }

    private companion object {
        const val TAG = "SsbActivity"
    }
}
