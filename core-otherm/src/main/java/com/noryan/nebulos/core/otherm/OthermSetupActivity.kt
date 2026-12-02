package com.noryan.nebulos.core.otherm

import android.app.Activity
import android.content.Intent
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.Process
import android.util.Log
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.View
import com.noryan.nebulos.api.CoreSession
import com.noryan.nebulos.api.NebulosCoreHost
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.System
import com.noryan.nebulos.api.crash.NebulosCrashGuard
import com.noryan.nebulos.api.menu.StateSupport
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.api.ui.UiOptions
import com.noryan.nebulos.recomp.RecompGameFiles
import java.io.File

/**
 * First launch (and after an update that changes the port): unpacks the disc and builds the game from it ([OthermBuild]) behind Nebulos's
 * loading screen, then starts [OthermActivity]. The game screen cannot do this itself: it loads the game library as it is created.
 */
class OthermSetupActivity : Activity() {
    private var hooks: NebulosCoreHost.Hooks? = null
    private val ui = Handler(Looper.getMainLooper())
    @Volatile private var closing = false
    private var inFront = false
    private var startWaiting = false

    private val session = object : CoreSession, StateSupport {
        override val stateUnavailableReason: String = "The game is still being built."
        override fun pause() {}
        override fun resume() {}
        override fun saveState(slot: Int) = false
        override fun loadState(slot: Int) = false
        override fun injectButton(pad: Pad, pressed: Boolean) {}
        override fun injectAxis(pad: Pad, value: Float) {}
        override fun close() {
            closing = true
            OthermBuild.cancel()
            ui.post { if (!isFinishing) finishAndRemoveTask() }
            ui.postDelayed({ Process.killProcess(Process.myPid()) }, 500)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        setContentView(View(this).apply { setBackgroundColor(android.graphics.Color.BLACK) })
        SaveRoot.adopt(intent)
        window.insetsController?.let {
            it.systemBarsBehavior = android.view.WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            it.hide(android.view.WindowInsets.Type.systemBars())
        }
        val h = NebulosCoreHost.install(this, session, System.WII,
            UiOptions(title = intent.getStringExtra("nebulos.title") ?: OthermCore.GAME_TITLE, loadingTimeoutMs = 6 * 60 * 60_000L, slowHint = false))
        hooks = h
        h.setLoadingText("Preparing ${OthermCore.GAME_TITLE}")
        // One build per process: the activity can be created again while one runs (the task brought back to the front).
        synchronized(OthermSetupActivity::class.java) {
            latest = this
            if (!building) {
                building = true
                val app = applicationContext
                val image = intent.getStringExtra(OthermCore.EXTRA_ROM_PATH).orEmpty()
                Thread({ work(app, image) }, "otherm-build").start()
            }
        }
    }

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        if (hooks?.dispatchKey(event) == true) return true
        if (event.keyCode == KeyEvent.KEYCODE_BACK) return true
        return super.dispatchKeyEvent(event)
    }

    override fun dispatchGenericMotionEvent(ev: MotionEvent): Boolean = hooks?.dispatchMotion(ev) == true || super.dispatchGenericMotionEvent(ev)

    override fun onPause() { inFront = false; hooks?.onPause(); super.onPause() }

    override fun onResume() {
        super.onResume()
        inFront = true
        if (startWaiting) start()
    }

    override fun onDestroy() { hooks?.onDestroy(); super.onDestroy() }

    private fun start() {
        if (closing || isFinishing) return
        // Android drops a screen started from the background: the game starts when the player is back.
        if (!inFront) { startWaiting = true; return }
        startWaiting = false
        // A launch of its own: Nebulos's crash guard refuses to start one launch twice, and this screen's launch ends here.
        startActivity(NebulosCrashGuard.stamp(Intent(intent).setClass(this, OthermActivity::class.java), OthermCore.id,
            intent.getStringExtra(NebulosCrashGuard.EXTRA_TITLE) ?: OthermCore.GAME_TITLE))
        finish()
    }

    companion object {
        private const val TAG = "OthermSetup"
        private var building = false
        @Volatile private var latest: OthermSetupActivity? = null

        private fun show(block: OthermSetupActivity.() -> Unit) = Handler(Looper.getMainLooper()).post { latest?.block() }

        private fun work(ctx: android.content.Context, image: String) {
            try {
                val dataRoot = File(ctx.getExternalFilesDir(null) ?: ctx.filesDir, "otherm").also { it.mkdirs() }
                val disc = OthermFiles.prepare(image, dataRoot) { f, text -> show { hooks?.setLoadingProgress(f, text) } }
                OthermBuild.build(ctx, disc) { f, text -> show { hooks?.setLoadingProgress(f, text) } }
                show { start() }
            } catch (f: RecompGameFiles.Failure) {
                Log.e(TAG, "setup failed: ${f.message}")
                show { hooks?.error(f.title, f.message ?: "The game could not be set up.", fatal = true) }
            } catch (t: Throwable) {
                Log.e(TAG, "setup crashed", t)
                show { hooks?.error(OthermCore.GAME_TITLE, "The game could not be set up: $t", fatal = true) }
            } finally {
                synchronized(OthermSetupActivity::class.java) { building = false }
            }
        }
    }
}
