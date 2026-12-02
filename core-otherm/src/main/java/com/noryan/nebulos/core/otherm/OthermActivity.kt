package com.noryan.nebulos.core.otherm

import android.content.Context
import android.content.Intent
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
import com.noryan.nebulos.api.crash.NebulosCrashGuard
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.api.ui.UiOptions
import com.noryan.nebulos.recomp.RecompGameFiles
import com.noryan.recompsdl.RecompPad
import com.noryan.recompsdl.SDLActivity
import com.noryan.recompsdl.SDLSurface
import java.io.File
import java.util.concurrent.CountDownLatch

/**
 * The game screen (`:otherm` process): the port's SDL3 activity. Nebulos owns the loading screen (with the first-launch unpacking progress), the Back menu,
 * notices and errors ([NebulosCoreHost]) and the physical controller (router -> [OthermSession] -> the SDL virtual gamepad). The port's own Options page stays
 * reachable with Select + Start (the Wii Remote's HOME in its controller profile).
 *
 * Start order: [setUp] (engine files, settings, environment) runs before the libraries load; SDL's thread then asks [getArguments] before it starts the game, and
 * that call waits until [prepare] (own thread) has checked the game files (and unpacked them again if they were removed). The library itself
 * is built beforehand by [OthermSetupActivity].
 */
class OthermActivity : SDLActivity() {
    private lateinit var session: OthermSession
    private var hooks: NebulosCoreHost.Hooks? = null
    private val ui = Handler(Looper.getMainLooper())
    private val ready = CountDownLatch(1)

    // The game library is the one this device built from the player's disc ([OthermBuild]), outside the app's own libraries.
    override fun getLibraries(): Array<String> = arrayOf("nod", "otherm_main")
    override fun loadLibraries() {
        java.lang.System.loadLibrary("nod")
        java.lang.System.load(OthermBuild.gameLibrary(this).absolutePath)
    }
    override fun getMainSharedObject(): String = OthermBuild.gameLibrary(this).absolutePath

    override fun createSDLSurface(context: Context): SDLSurface = OthermSurface(context)

    override fun onCreate(savedInstanceState: Bundle?) {
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        // Only the Nebulos virtual pad (vendor 0x5243 / product 0x0001) may become a game controller: real controllers are consumed by Nebulos's InputRouter.
        env("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x5243/0x0001")
        env("SDL_JOYSTICK_HIDAPI", "0")
        env("SDL_ACCELEROMETER_AS_JOYSTICK", "0")
        env("SDL_ANDROID_TRAP_BACK_BUTTON", "1")
        SaveRoot.adopt(intent)
        instance = this
        // Before the libraries load (super.onCreate): the game reads its settings file once, as early as that.
        val setUp = runCatching { setUp() }
        super.onCreate(savedInstanceState)
        if (mBrokenLibraries) return
        immersive()
        session = OthermSession(this)
        val h = NebulosCoreHost.install(this, session, System.WII, UiOptions(title = intent.getStringExtra("nebulos.title") ?: OthermCore.GAME_TITLE, loadingTimeoutMs = 60 * 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        h.setTargetFps(60)
        h.setLoadingText("Starting ${OthermCore.GAME_TITLE}")
        try { RecompPad.nativeStart() } catch (t: Throwable) { Log.e(TAG, "virtual pad: $t") }
        session.states = setUp.getOrElse { t ->
            Log.e(TAG, "set up failed", t)
            h.error(OthermCore.GAME_TITLE, "Could not prepare the game's folders: ${t.message ?: t}", fatal = true)
            return   // SDL's thread stays parked in getArguments: the game never starts
        }
        Thread({ prepare(h) }, "otherm-prepare").start()
    }

    /** The engine's files, the settings file and the environment the game starts with; quick (nothing is unpacked from the disc here). Returns the states folder. */
    private fun setUp(): File {
        val data = dataDir()
        val runtime = OthermFiles.runtimeDir(this)
        OthermFiles.writeConfig(data, OthermFiles.gameDir(image(), data))
        val profile = File(data, "Metroid.ini")
        if (!profile.exists()) assets.open("otherm_Metroid.ini").use { i -> profile.outputStream().use { o -> i.copyTo(o) } }
        val states = runCatching { SaveRoot.coreSubDir(this, OthermCore.id, "states") }.getOrNull() ?: File(data, "States")
        states.mkdirs()
        // The game's own saves live in the Wii's memory (NAND); that folder goes to _Nebulos too.
        val saves = runCatching { SaveRoot.coreSubDir(this, OthermCore.id, "save") }.getOrNull()
        env("OTHERM_DATA_DIR", data.absolutePath)
        env("OTHERM_RUNTIME_DIR", runtime.absolutePath)
        env("OTHERM_STATE_DIR", states.absolutePath)
        if (saves != null) env("OTHERM_TITLE_SAVE_DIR", saves.absolutePath) else Log.w(TAG, "no save folder: saves stay in the game's memory folder")
        env("OTHERM_SKIP_LAUNCHER", "1")
        // A mobile graphics driver keeps every built shader mapped: building all ~14,600 at start ran the game out of memory. The ones a
        // playthrough uses first are built ahead, the rest when first drawn.
        env("AURORA_PIPELINE_PREWARM_LIMIT", PREWARM_SHADERS.toString())
        env("TMPDIR", cacheDir.absolutePath)
        // Debugging aid: KEY=VALUE lines in <external files>/runtime-env-otherm.txt become environment variables of the game
        runCatching { File(getExternalFilesDir(null), "runtime-env-otherm.txt").takeIf { it.isFile }?.readLines()?.forEach { l -> l.split("=", limit = 2).takeIf { it.size == 2 && it[0].isNotBlank() }?.let { env(it[0].trim(), it[1].trim()) } } }
        return states
    }

    private fun dataDir() = File(getExternalFilesDir(null) ?: filesDir, "otherm").also { it.mkdirs() }
    private fun image() = intent.getStringExtra(OthermCore.EXTRA_ROM_PATH).orEmpty()

    /** Off the main thread: the game files (first launch: unpacked from the disc image) -> release SDL's thread. */
    private fun prepare(h: NebulosCoreHost.Hooks) {
        fun fail(title: String, msg: String) {
            ui.post { h.error(title, msg, fatal = true) }   // SDL's thread stays parked in getArguments: the game never starts
        }
        try {
            OthermFiles.prepare(image(), dataDir()) { f, text -> ui.post { h.setLoadingProgress(f, text) } }
            ui.post { h.setLoadingText("Starting ${OthermCore.GAME_TITLE}") }
            ready.countDown()
            ui.post { h.onGameReadyAfterPicture(settleMs = 500) }
        } catch (f: RecompGameFiles.Failure) {
            Log.e(TAG, "prepare failed: ${f.message}")
            fail(f.title, f.message ?: "Could not prepare the game files.")
        } catch (t: Throwable) {
            Log.e(TAG, "prepare crashed", t)
            fail(OthermCore.GAME_TITLE, "Could not prepare the game files: $t")
        }
    }

    /** SDL's thread, before the game starts: waits for [prepare]. */
    override fun getArguments(): Array<String> {
        ready.await()
        return arrayOf()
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
        return true // controller input reaches the game through the virtual gamepad only
    }

    override fun dispatchGenericMotionEvent(ev: MotionEvent): Boolean {
        if (hooks?.dispatchMotion(ev) == true) return true
        if (ev.source and (InputDevice.SOURCE_JOYSTICK or InputDevice.SOURCE_GAMEPAD or InputDevice.SOURCE_DPAD) != 0) return true
        return super.dispatchGenericMotionEvent(ev)
    }

    override fun onPause() {
        hooks?.onPause()
        // Leaving the app: the game is paused first (it has a moment before its surface goes). Left running, it froze for good on coming back.
        if (::session.isInitialized) session.background(true)
        super.onPause()
    }

    override fun onResume() {
        super.onResume()
        if (::session.isInitialized) session.background(false)
    }

    override fun onDestroy() {
        hooks?.onDestroy()
        super.onDestroy()
        // The engine owns global state and threads: a fresh process on each launch.
        android.os.Process.killProcess(android.os.Process.myPid())
    }

    companion object {
        private const val TAG = "OthermActivity"
        private const val PREWARM_SHADERS = 1500
        @Volatile private var instance: OthermActivity? = null

        // What the port asks of its activity (runtime/src/android/android_bridge.cpp looks these up by name). The port's updater and file picker are not used here.
        @JvmStatic fun quitApp() { instance?.let { a -> a.runOnUiThread { a.session.close() } } }

        @JvmStatic fun restartApp() {
            val a = instance ?: return
            a.startActivity(Intent(a, OthermRestartActivity::class.java)
                .putExtra(OthermRestartActivity.EXTRA_PID, android.os.Process.myPid())
                // A new launch id: the crash guard would take the old one for a crashed game starting by itself.
                .putExtra(OthermRestartActivity.EXTRA_GAME, NebulosCrashGuard.stamp(Intent(a.intent), OthermCore.id,
                    a.intent.getStringExtra(NebulosCrashGuard.EXTRA_TITLE) ?: OthermCore.GAME_TITLE))
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK))
        }

        @Suppress("unused") @JvmStatic fun pickDisc() {}
        @Suppress("unused", "UNUSED_PARAMETER") @JvmStatic fun openDocument(uri: String): Int = -1
        @Suppress("unused", "UNUSED_PARAMETER") @JvmStatic fun httpGet(url: String, accept: String, status: IntArray): ByteArray? = null
        @Suppress("unused", "UNUSED_PARAMETER") @JvmStatic fun download(url: String, path: String): Boolean = false
        @Suppress("unused", "UNUSED_PARAMETER") @JvmStatic fun installPackage(path: String): Boolean = false
    }
}
