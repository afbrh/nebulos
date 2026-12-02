package com.noryan.nebulos.core.nsmbu

import android.app.Activity
import android.content.Context
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.system.Os
import android.util.Log
import android.view.Gravity
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.Surface
import android.view.SurfaceHolder
import android.view.SurfaceView
import android.widget.FrameLayout
import com.noryan.nebulos.api.NebulosCoreHost
import com.noryan.nebulos.api.System
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.api.ui.UiOptions
import com.noryan.nebulos.recomp.RecompGameFiles
import com.noryan.nebulos.recomp.RecompSaveData
import java.io.File

/**
 * The game screen (`:nsmbu` process). The game runs in a 32-bit program of its own (libnsmbu_game32.so, started by libnsmbu_host.so), which sends its
 * frames here to be shown on this surface and receives the controller. Nebulos owns the loading screen, the Back menu, notices and errors
 * ([NebulosCoreHost]) and the physical controller (router -> [NsmbuSession]).
 */
class NsmbuActivity : Activity(), SurfaceHolder.Callback {
    private external fun nativeStart(libDir: String, filesDir: String)
    private external fun nativeSurface(surface: Surface?)
    external fun nativePad(buttons: Int, lx: Float, ly: Float, rx: Float, ry: Float, lt: Float, rt: Float)
    external fun nativePause(paused: Boolean)
    external fun nativeStop()

    private val ui = Handler(Looper.getMainLooper())
    private lateinit var session: NsmbuSession
    private var hooks: NebulosCoreHost.Hooks? = null
    private var dataRoot: File? = null   // set once the game files are ready
    private var surfaceReady = false
    private var started = false

    /** The picture is 4:3 on any screen. */
    private class Screen(context: Context) : SurfaceView(context) {
        override fun onMeasure(widthMeasureSpec: Int, heightMeasureSpec: Int) {
            var w = MeasureSpec.getSize(widthMeasureSpec)
            var h = MeasureSpec.getSize(heightMeasureSpec)
            if (w * 3 > h * 4) w = h * 4 / 3 else h = w * 3 / 4
            setMeasuredDimension(w, h)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        java.lang.System.loadLibrary("nsmbu_host")
        SaveRoot.adopt(intent)
        val screen = Screen(this)
        screen.holder.setFixedSize(1280, 960)
        screen.holder.addCallback(this)
        setContentView(FrameLayout(this).apply {
            setBackgroundColor(android.graphics.Color.BLACK)
            addView(screen, FrameLayout.LayoutParams(FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT, Gravity.CENTER))
        })
        immersive()
        session = NsmbuSession(this)
        val h = NebulosCoreHost.install(this, session, System.SWITCH, UiOptions(title = intent.getStringExtra("nebulos.title") ?: NsmbuCore.GAME_TITLE, loadingTimeoutMs = 60 * 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        h.setTargetFps(60)
        h.setLoadingText("Starting ${NsmbuCore.GAME_TITLE}")
        Thread({ prepare(h) }, "nsmbu-prepare").start()
    }

    /** Off the main thread: the game files (first launch: taken out of the XCI), the saves' link, the environment the program starts with. */
    private fun prepare(h: NebulosCoreHost.Hooks) {
        try {
            val root = File(filesDir, "nsmbu").also { it.mkdirs() }
            val game = NsmbuFiles.prepare(this, intent.getStringExtra(NsmbuCore.EXTRA_ROM_PATH).orEmpty(), root) { f, text ->
                ui.post { if (f.isNaN()) h.setLoadingText(text) else h.setLoadingProgress(f, text) }
            }
            if (RecompSaveData.link(this, "nsmbu", root) == null) Log.w(TAG, "saves link failed: saves stay in files/nsmbu/save")
            env("T32_GAME_DIR", game.absolutePath)
            env("T32_LOG", File(getExternalFilesDir(null) ?: filesDir, "nsmbu.log").absolutePath)
            // Debugging aid: KEY=VALUE lines in <external files>/runtime-env-nsmbu.txt become environment variables of the program
            runCatching { File(getExternalFilesDir(null), "runtime-env-nsmbu.txt").takeIf { it.isFile }?.readLines()?.forEach { l -> l.split("=", limit = 2).takeIf { it.size == 2 && it[0].isNotBlank() }?.let { env(it[0].trim(), it[1].trim()) } } }
            ui.post {
                h.setLoadingText("Starting ${NsmbuCore.GAME_TITLE}")
                dataRoot = root
                startWhenReady()
            }
        } catch (f: RecompGameFiles.Failure) {
            Log.e(TAG, "prepare failed: ${f.message}")
            ui.post { h.error(f.title, f.message ?: "Could not prepare the game files.", fatal = true) }
        } catch (t: Throwable) {
            Log.e(TAG, "prepare crashed", t)
            ui.post { h.error(NsmbuCore.GAME_TITLE, "Could not prepare the game files: $t", fatal = true) }
        }
    }

    /** On the main thread, which lives as long as the process: the program is told to end when the thread that started it does. */
    private fun startWhenReady() {
        val root = dataRoot ?: return
        if (started || !surfaceReady || isFinishing) return
        started = true
        nativeStart(applicationInfo.nativeLibraryDir, root.absolutePath)
        nativePause(session.paused)
    }

    override fun surfaceCreated(holder: SurfaceHolder) {}

    override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) {
        nativeSurface(holder.surface)
        surfaceReady = true
        startWhenReady()
    }

    override fun surfaceDestroyed(holder: SurfaceHolder) {
        surfaceReady = false
        nativeSurface(null)
    }

    /** Called from host.c (its own thread) once the game has been drawing for a second. */
    @Suppress("unused", "UNUSED_PARAMETER")
    fun gameStarted(unused: Int) { ui.post { hooks?.onGameReady() } }

    /** Called from host.c when the game's program has ended: [status] its exit code, 128 + the signal, or -1. */
    @Suppress("unused")
    fun gameEnded(status: Int) {
        ui.post {
            if (isFinishing || session.closing) return@post
            if (status == 0) session.close()
            else hooks?.error(NsmbuCore.GAME_TITLE, "The game stopped unexpectedly (code $status).\nDetails: ${File(getExternalFilesDir(null), "nsmbu.log")}", fatal = true)
        }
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
        return true // controller input reaches the game through the session only
    }

    override fun dispatchGenericMotionEvent(ev: MotionEvent): Boolean {
        if (hooks?.dispatchMotion(ev) == true) return true
        if (ev.source and (InputDevice.SOURCE_JOYSTICK or InputDevice.SOURCE_GAMEPAD or InputDevice.SOURCE_DPAD) != 0) return true
        return super.dispatchGenericMotionEvent(ev)
    }

    override fun onPause() {
        hooks?.onPause()
        session.releaseAll()
        if (started) nativePause(true)
        super.onPause()
    }

    override fun onResume() {
        super.onResume()
        if (started) nativePause(session.paused)
    }

    override fun onDestroy() {
        hooks?.onDestroy()
        if (started) nativeStop()
        super.onDestroy()
        android.os.Process.killProcess(android.os.Process.myPid())   // a fresh process on each launch
    }

    private companion object { const val TAG = "NsmbuActivity" }
}
