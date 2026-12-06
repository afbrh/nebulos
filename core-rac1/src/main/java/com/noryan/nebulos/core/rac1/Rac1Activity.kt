package com.noryan.nebulos.core.rac1

import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.util.Log
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import com.google.androidgamesdk.GameActivity
import com.noryan.nebulos.api.NebulosCoreHost
import com.noryan.nebulos.api.System
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.api.ui.UiOptions
import java.io.File

/**
 * The Ratchet & Clank game screen (`:rac1` process): rac-rs's `android_main` runs inside android-activity's GameActivity glue (librac1_android.so). Nebulos owns the loading screen, the
 * Back menu and the physical controller (router -> [Rac1Session] -> [nativePad]). The game reads the disc image in place; everything it writes goes to `files/rac1/player`.
 */
class Rac1Activity : GameActivity() {
    private lateinit var session: Rac1Session
    private var hooks: NebulosCoreHost.Hooks? = null
    private val ui = Handler(Looper.getMainLooper())

    external fun nativePad(buttons: Int, lt: Int, rt: Int, lx: Int, ly: Int, rx: Int, ry: Int)

    override fun onCreate(savedInstanceState: Bundle?) {
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        SaveRoot.adopt(intent)
        // android_main reads files/rac1/launch.cfg when the native glue starts (inside super.onCreate)
        val rom = intent.getStringExtra(Rac1Core.EXTRA_ROM_PATH).orEmpty()
        val root = File(filesDir, "rac1").apply { mkdirs() }
        val extra = getExternalFilesDir(null)?.let { File(it, "rac1_env.txt") }?.takeIf { it.isFile }?.readLines().orEmpty().filter { it.isNotBlank() }.joinToString("") { "env=${it.trim()}\n" }   // test hook
        File(root, "launch.cfg").writeText("iso=$rom\n$extra")
        assets.open("rac1/stubs.txt").use { i -> File(root, "stubs.txt").outputStream().use { o -> i.copyTo(o) } }
        getExternalFilesDir(null)?.let { File(it, "rac1_pc.txt") }?.takeIf { it.isFile }?.let { src ->   // test hook: pc_options.txt for the game
            File(root, "player").apply { mkdirs() }.let { src.copyTo(File(it, "pc_options.txt"), overwrite = true) }
        }
        // First start (a marker file): render at 75% of the screen (the PS2 picture is 640x448). At 100% the Adreno 740 is the limit (about 15 fields a second); the game's own Options page keeps the player's choice afterwards.
        File(root, "player").apply { mkdirs() }.let { dir ->
            val marker = File(dir, ".nebulos-defaults-1")
            if (!marker.exists()) {
                val f = File(dir, "pc_options.txt")
                val old = if (f.exists()) f.readLines().filter { it.isNotBlank() && !it.startsWith("renderscale=") } else listOf("version=1")
                f.writeText((old + "renderscale=75").joinToString("\n") + "\n")
                marker.writeText("1")
            }
        }
        super.onCreate(savedInstanceState)
        immersive()
        session = Rac1Session(this, Rac1Core.STATE_UNAVAILABLE_REASON) { b, l, r, lx, ly, rx, ry -> nativePad(b, l, r, lx, ly, rx, ry) }
        val h = NebulosCoreHost.install(this, session, System.PS2, UiOptions(title = intent.getStringExtra("nebulos.title") ?: Rac1Core.GAME_TITLE, loadingTimeoutMs = 10 * 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        h.setTargetFps(60)
        h.setLoadingText("Starting Ratchet & Clank")
        ui.postDelayed({ h.onGameReadyAfterPicture(settleMs = 500) }, 1000)
    }

    private fun immersive() {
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

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        if (hooks?.dispatchKey(event) == true) return true
        if (event.keyCode == KeyEvent.KEYCODE_BACK) return true
        when (event.keyCode) {
            KeyEvent.KEYCODE_VOLUME_UP, KeyEvent.KEYCODE_VOLUME_DOWN, KeyEvent.KEYCODE_VOLUME_MUTE -> return super.dispatchKeyEvent(event)
        }
        return true // controller input arrives through the session only
    }

    override fun dispatchGenericMotionEvent(ev: MotionEvent): Boolean {
        if (hooks?.dispatchMotion(ev) == true) return true
        if (ev.source and (InputDevice.SOURCE_JOYSTICK or InputDevice.SOURCE_GAMEPAD or InputDevice.SOURCE_DPAD) != 0) return true
        return super.dispatchGenericMotionEvent(ev)
    }

    override fun onPause() { hooks?.onPause(); super.onPause() }

    companion object { private const val TAG = "Rac1" }
}
