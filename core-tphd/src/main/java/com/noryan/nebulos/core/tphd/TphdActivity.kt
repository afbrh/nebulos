package com.noryan.nebulos.core.tphd

import com.noryan.nebulos.api.StagedGameLibrary
import android.os.Bundle
import android.system.Os
import android.util.Log
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import com.noryan.nebulos.api.NebulosCoreHost
import com.noryan.nebulos.api.System
import com.noryan.nebulos.api.ui.UiOptions
import dev.tphd.sdl.SDLActivity
import java.io.File

/**
 * The Twilight Princess HD game screen (`:tphd` process): SDL's activity around the recompiled game (libtphd_main.so). Nebulos owns the loading screen,
 * the Back menu, notices, errors and the physical controller (router -> [TphdSession] -> the SDL virtual gamepad). On the first launch the game's files
 * are unpacked from the user's `.wua` before the game thread starts ([getArguments] waits for that).
 */
class TphdActivity : SDLActivity() {
    private lateinit var session: TphdSession
    private var hooks: NebulosCoreHost.Hooks? = null
    private var rom = ""
    private var problem: String? = null
    private val prepared = java.util.concurrent.CountDownLatch(1)
    @Volatile private var gameDir: String = ""
    @Volatile private var saveDir: String = ""

    /** The game's library is not in the APK: the Mac builder made it from the player's game ([StagedGameLibrary]). */
    override fun getLibraries(): Array<String> {
        StagedGameLibrary.load(this, TphdCore.id, "tphd_main", TphdCore.ENGINE_ID, TphdCore.GAME_TITLE)?.let { throw UnsatisfiedLinkError(it) }
        return arrayOf()
    }

    /** SDL starts the game from the library [getLibraries] loaded (the app's own private copy). */
    override fun getMainSharedObject(): String = StagedGameLibrary.file(this, TphdCore.id, "tphd_main").absolutePath

    /** Called on SDL's game thread: waits until the files are ready. */
    override fun getArguments(): Array<String> {
        prepared.await()
        return arrayOf("--game", gameDir, "--save", saveDir)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        rom = intent.getStringExtra(TphdCore.EXTRA_ROM_PATH).orEmpty()
        // Only the Nebulos virtual pad (vendor 0x5243 / product 0x0001) may become a gamepad: real controllers are consumed by Nebulos's InputRouter.
        env("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x5243/0x0001")
        env("SDL_JOYSTICK_HIDAPI", "0")
        env("SDL_ACCELEROMETER_AS_JOYSTICK", "0")
        val home = File(getExternalFilesDir(null) ?: filesDir, "tphd").also { it.mkdirs() }
        env("TPHD_HOME", home.absolutePath)
        // A Pro Controller is offered beside the GamePad (the library feeds whichever the game reads): choosing it on the game's Controller
        // Selection screen puts the menus on the one screen. (The variable's presence is what counts.)
        env("WWHD_PRO_CONTROLLER", "1")
        env("WWHD_ASPECT", "original")    // the game's own 16:9, as the Switch games (TopPicture puts it at the top)
        env("WWHD_VIEW_BUTTON", "0")      // no touch button for the GamePad picture
        com.noryan.nebulos.api.save.SaveRoot.adopt(intent)
        saveDir = com.noryan.nebulos.api.save.SaveRoot.coreSubDir(this, "tphd", "save").absolutePath
        super.onCreate(savedInstanceState)
        immersive()
        com.noryan.nebulos.recomp.TopPicture.apply(this)
        session = TphdSession(this, TphdCore.STATE_UNAVAILABLE_REASON)
        val h = NebulosCoreHost.install(this, session, System.WIIU, UiOptions(title = intent.getStringExtra("nebulos.title") ?: TphdCore.GAME_TITLE, loadingTimeoutMs = 30 * 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        h.setTargetFps(60)
        h.setLoadingText("Starting Twilight Princess HD")
        Thread({
            try {
                gameDir = TphdFiles.ensure(this, rom, intent.getStringExtra(com.noryan.nebulos.api.EXTRA_DATA_DIR)) { _, text -> runOnUiThread { hooks?.setLoadingText(text) } }.absolutePath
                prepared.countDown()
                runOnUiThread {
                    h.setLoadingText("Starting Twilight Princess HD")
                    try { TphdPad.nativeStart() } catch (t: Throwable) { Log.e(TAG, "virtual pad: $t") }
                    h.onGameReadyAfterPicture(settleMs = 1500)
                }
            } catch (t: Throwable) {
                Log.e(TAG, "preparing the game files", t)
                runOnUiThread { h.error(TphdCore.GAME_TITLE, t.message ?: "The game's files could not be set up.", fatal = true) }
            }
        }, "tphd-prepare").start()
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
        runCatching { TphdPad.nativeReleaseAll() }
        super.onPause()
    }

    override fun onDestroy() {
        hooks?.onDestroy()
        super.onDestroy()
        // The game owns global state, threads and a fixed address range: a fresh process on each launch.
        android.os.Process.killProcess(android.os.Process.myPid())
    }

    private companion object { const val TAG = "TphdActivity" }
}
