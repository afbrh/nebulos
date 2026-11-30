package com.noryan.nebulos.core.albw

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
import java.io.File

/**
 * The game screen (`:albw` process). The game runs in a 32-bit program of its own (libalbw_game32.so, started by libalbw_host.so), which sends its
 * frames here to be shown on this surface and receives the controller and touches. Nebulos owns the loading screen, the Back menu, notices and errors
 * ([NebulosCoreHost]) and the physical controller (router -> [AlbwSession]).
 */
class AlbwActivity : Activity(), SurfaceHolder.Callback {
    private external fun nativeStart(libDir: String, filesDir: String)
    private external fun nativeSurface(surface: Surface?)
    external fun nativePad(buttons: Int, lx: Float, ly: Float, rx: Float, ry: Float, lt: Float, rt: Float)
    external fun nativePause(paused: Boolean)
    private external fun nativeTouch(action: Int, x: Float, y: Float)
    external fun nativeQuit()
    external fun nativeStop()

    private val ui = Handler(Looper.getMainLooper())
    private lateinit var session: AlbwSession
    private var hooks: NebulosCoreHost.Hooks? = null
    private var dataRoot: File? = null   // set once the game is ready to start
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
        java.lang.System.loadLibrary("albw_host")
        SaveRoot.adopt(intent)
        val screen = Screen(this)
        screen.holder.setFixedSize(1280, 960)
        screen.holder.addCallback(this)
        // a finger on the picture is the stylus: the port's second screen (R3) and its menu take it as the mouse
        screen.setOnTouchListener { v, e ->
            val action = when (e.actionMasked) {
                MotionEvent.ACTION_DOWN -> 1
                MotionEvent.ACTION_MOVE -> 2
                MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> 0
                else -> return@setOnTouchListener true
            }
            if (started && v.width > 0 && v.height > 0) runCatching { nativeTouch(action, e.x * 1280f / v.width, e.y * 960f / v.height) }
            true
        }
        setContentView(FrameLayout(this).apply {
            setBackgroundColor(android.graphics.Color.BLACK)
            addView(screen, FrameLayout.LayoutParams(FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT, Gravity.CENTER))
        })
        immersive()
        session = AlbwSession(this)
        val h = NebulosCoreHost.install(this, session, System.N3DS, UiOptions(title = intent.getStringExtra("nebulos.title") ?: AlbwCore.GAME_TITLE, loadingTimeoutMs = 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        h.setTargetFps(60)
        h.setLoadingText("Starting ${AlbwCore.GAME_TITLE}")
        Thread({ prepare(h) }, "albw-prepare").start()
    }

    /** Off the main thread: the ROM, the game's library, the folders, and the environment the program starts with. */
    private fun prepare(h: NebulosCoreHost.Hooks) {
        try {
            val environment = AlbwFiles.prepare(this, intent.getStringExtra(AlbwCore.EXTRA_ROM_PATH).orEmpty())
            for ((k, v) in environment) env(k, v)
            ui.post {
                dataRoot = File(environment.getValue("ALBW_DATA_DIR"))
                startWhenReady()
            }
        } catch (f: AlbwFiles.Failure) {
            Log.e(TAG, "prepare: ${f.message}")
            ui.post { h.error(AlbwCore.GAME_TITLE, f.message ?: "Could not prepare the game.", fatal = true) }
        } catch (t: Throwable) {
            Log.e(TAG, "prepare failed", t)
            ui.post { h.error(AlbwCore.GAME_TITLE, "Could not prepare the game: ${t.message ?: t}", fatal = true) }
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
            if (isFinishing) return@post
            if (status == 0 || session.closing) session.ended()
            else hooks?.error(AlbwCore.GAME_TITLE, "The game stopped unexpectedly (code $status).\nDetails: logcat, tag albw.", fatal = true)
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

    private companion object { const val TAG = "AlbwActivity" }
}
