package com.noryan.nebulos.core.gba

import android.os.Bundle
import android.view.KeyEvent
import android.view.MotionEvent
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import com.noryan.nebulos.api.NebulosCoreHost
import com.noryan.nebulos.api.System
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.api.ui.UiOptions
import com.noryan.nebulos.shared.EmulatorScreen
import java.io.File

/**
 * The game screen (`:gba` process). Nebulos owns the loading screen, the Back menu, notices and errors ([NebulosCoreHost]) and the controller (router ->
 * [GbaSession]); the picture is the shared [EmulatorScreen]: the game's own size, whole-number scale, LCD pixel grid.
 */
class GbaActivity : ComponentActivity() {
    private lateinit var session: GbaSession
    private var hooks: NebulosCoreHost.Hooks? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        SaveRoot.adopt(intent)
        immersive()
        val rom = intent.getStringExtra(GbaCore.EXTRA_ROM_PATH).orEmpty()
        val title = intent.getStringExtra("nebulos.title") ?: "Game Boy"
        val saves = SaveRoot.coreSubDir(applicationContext, "gba", "saves/${SaveRoot.gameKey(applicationContext, rom)}").also { it.mkdirs() }
        session = GbaSession(this, applicationContext, rom, saves)
        val sys = if (session.isGba) System.GBA else System.GB
        // The picture first: setContent replaces the window's content, so Nebulos's own layers (loading screen, menu) go on top of it afterwards.
        setContent {
            EmulatorScreen(session, onClose = { session.close() }, ownControls = false,
                externalKeys = { session.keys }, isPaused = { session.paused }, onFirstFrame = { hooks?.onGameReadyAfterPicture(settleMs = 300) })
        }
        window.decorView.postDelayed({ android.util.Log.i("GbaActivity", "content ${findViewById<android.view.View>(android.R.id.content).width}x${findViewById<android.view.View>(android.R.id.content).height} decor ${window.decorView.width}x${window.decorView.height}") }, 4000)
        val h = NebulosCoreHost.install(this, session, sys, UiOptions(title = title))
        hooks = h
        h.setTargetFps(60)
        h.setLoadingText("Starting $title")
        if (!session.opened) h.error(title, "This file is not a Game Boy, Game Boy Color or Game Boy Advance game.", fatal = true)
    }

    private fun immersive() {
        window.attributes = window.attributes.also { it.layoutInDisplayCutoutMode = android.view.WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS }
        androidx.core.view.WindowCompat.setDecorFitsSystemWindows(window, false)
        androidx.core.view.WindowInsetsControllerCompat(window, window.decorView).apply {
            systemBarsBehavior = androidx.core.view.WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            hide(androidx.core.view.WindowInsetsCompat.Type.systemBars())
        }
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) { super.onWindowFocusChanged(hasFocus); if (hasFocus) immersive() }

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        if (hooks?.dispatchKey(event) == true) return true
        if (event.keyCode == KeyEvent.KEYCODE_BACK) return true
        return when (event.keyCode) {
            KeyEvent.KEYCODE_VOLUME_UP, KeyEvent.KEYCODE_VOLUME_DOWN, KeyEvent.KEYCODE_VOLUME_MUTE -> super.dispatchKeyEvent(event)
            else -> true
        }
    }

    override fun dispatchGenericMotionEvent(ev: MotionEvent): Boolean {
        if (hooks?.dispatchMotion(ev) == true) return true
        return super.dispatchGenericMotionEvent(ev)
    }

    override fun onPause() { hooks?.onPause(); if (::session.isInitialized) session.releaseAll(); super.onPause() }

    override fun onDestroy() {
        hooks?.onDestroy()
        if (::session.isInitialized) session.close()
        super.onDestroy()
        android.os.Process.killProcess(android.os.Process.myPid())   // a fresh process on each launch
    }
}
