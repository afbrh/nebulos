package com.noryan.nebulos

import android.os.Bundle
import java.io.File
import android.view.WindowManager
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.viewModels
import androidx.core.splashscreen.SplashScreen.Companion.installSplashScreen
import androidx.lifecycle.lifecycleScope
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat
import com.noryan.nebulos.ui.NebulosRoot
import com.noryan.nebulos.ui.theme.NebulosTheme

class MainActivity : ComponentActivity() {
    private val vm: MainViewModel by viewModels()

    override fun onCreate(savedInstanceState: Bundle?) {
        installSplashScreen()
        com.noryan.nebulos.system.Sfx.load(this)
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        hideStatusBar()
        // Controllers don't touch the screen; keep the display awake so input focus isn't lost.
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        applyDebugRoots(intent)
        if (savedInstanceState == null) returnToRunningGame(intent)
        setContent { NebulosTheme { NebulosRoot(vm) } }
        watchForAccessGrant()
        com.noryan.nebulos.system.DeviceSettings.applyDefaultsOnce(this)
        com.noryan.nebulos.system.DeviceSettings.applyRefreshDefaultOnce(this)
        com.noryan.nebulos.system.DeviceSettings.applyChosenRate(this)
    }

    /**
     * The All files switch is flipped in a system screen outside the app. Poll while it is open and, the moment it
     * turns on, move on immediately: advance the setup and pull Nebulos back in front of the system screen, so the
     * user doesn't have to press Back first.
     */
    private fun watchForAccessGrant() {
        if (android.os.Environment.isExternalStorageManager()) return
        lifecycleScope.launch {
            while (!android.os.Environment.isExternalStorageManager()) delay(250)
            vm.refreshAccess()
            runCatching {
                startActivity(android.content.Intent(this@MainActivity, MainActivity::class.java).addFlags(
                    android.content.Intent.FLAG_ACTIVITY_NEW_TASK or android.content.Intent.FLAG_ACTIVITY_REORDER_TO_FRONT or
                        android.content.Intent.FLAG_ACTIVITY_SINGLE_TOP))
            }
            // Fallback where the OS refuses a background start: ask the task to come forward directly.
            runCatching {
                (getSystemService(android.content.Context.ACTIVITY_SERVICE) as android.app.ActivityManager).moveTaskToFront(taskId, 0)
            }
        }
    }

    /** X and Start open Settings wherever focus happens to be (a controller press must work even before anything is focused). B / Back opens it too (see MainScreen). */
    override fun dispatchKeyEvent(event: android.view.KeyEvent): Boolean {
        if ((event.keyCode == android.view.KeyEvent.KEYCODE_BUTTON_X || event.keyCode == android.view.KeyEvent.KEYCODE_BUTTON_START) && vm.settingsOpen.value.not() && vm.editor.value == null) {
            if (event.action == android.view.KeyEvent.ACTION_UP) vm.toggleSettings()
            return true
        }
        // L1 / L2 and R1 / R2 move the game list's category tabs left / right (here, not in Compose: it must work before anything has focus).
        val dir = when (event.keyCode) {
            android.view.KeyEvent.KEYCODE_BUTTON_L1, android.view.KeyEvent.KEYCODE_BUTTON_L2 -> -1
            android.view.KeyEvent.KEYCODE_BUTTON_R1, android.view.KeyEvent.KEYCODE_BUTTON_R2 -> 1
            else -> 0
        }
        if (dir != 0 && !vm.settingsOpen.value && vm.editor.value == null) {
            if (event.action == android.view.KeyEvent.ACTION_DOWN && event.repeatCount == 0) vm.stepCategory(dir)
            return true
        }
        // Menu sounds: a tick for the D-pad, a blip for A, a lower one for B (home screens only: games run in their own screens).
        if (event.action == android.view.KeyEvent.ACTION_DOWN && vm.launchProgress.value == null) when (event.keyCode) {
            android.view.KeyEvent.KEYCODE_DPAD_UP, android.view.KeyEvent.KEYCODE_DPAD_DOWN, android.view.KeyEvent.KEYCODE_DPAD_LEFT, android.view.KeyEvent.KEYCODE_DPAD_RIGHT ->
                com.noryan.nebulos.system.Sfx.play(com.noryan.nebulos.system.Sfx.Kind.MOVE)
            android.view.KeyEvent.KEYCODE_BUTTON_A -> if (event.repeatCount == 0) com.noryan.nebulos.system.Sfx.play(com.noryan.nebulos.system.Sfx.Kind.SELECT)
            android.view.KeyEvent.KEYCODE_BUTTON_B -> if (event.repeatCount == 0) com.noryan.nebulos.system.Sfx.play(com.noryan.nebulos.system.Sfx.Kind.BACK)
        }
        return super.dispatchKeyEvent(event)
    }

    override fun onNewIntent(intent: android.content.Intent) {
        super.onNewIntent(intent); applyDebugRoots(intent); vm.checkCrashes(); returnToRunningGame(intent)
        // Home pressed while Nebulos is the home app: come back to the plain games list, not a half-open Settings/editor.
        if (intent.hasCategory(android.content.Intent.CATEGORY_HOME)) vm.showHome()
    }

    /** The launcher icon (not Home) while a game is alive in the background takes you back to that game, not the list. */
    private fun returnToRunningGame(i: android.content.Intent?) {
        if (i?.action != android.content.Intent.ACTION_MAIN || !i.hasCategory(android.content.Intent.CATEGORY_LAUNCHER) ||
            i.hasCategory(android.content.Intent.CATEGORY_HOME)) return
        runCatching { com.noryan.nebulos.api.crash.NebulosCrashGuard.bringRunningGameToFront(this) }
    }

    override fun onResume() { super.onResume(); vm.checkCrashes(); com.noryan.nebulos.system.Kiosk.apply(this) }

    /** Debug builds only: `--es nebulos.debug.roots /a:/b` restricts the folder search to those roots (test hook). */
    private fun applyDebugRoots(i: android.content.Intent?) {
        if (!BuildConfig.DEBUG) return
        i?.getStringExtra("nebulos.debug.roots")?.let { r -> vm.debugRoots = r.split(':').filter { it.isNotBlank() }.map(::File) }
    }

    private fun hideStatusBar() {
        WindowCompat.setDecorFitsSystemWindows(window, false)
        val c = WindowInsetsControllerCompat(window, window.decorView)
        // Status bar and the navigation bar's swipe pill: hidden, so the list runs to the bottom edge (a swipe from the edge shows them for a moment).
        c.hide(WindowInsetsCompat.Type.statusBars() or WindowInsetsCompat.Type.navigationBars())
        c.systemBarsBehavior = WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) hideStatusBar()
    }
}
