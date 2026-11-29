package com.noryan.nebulos.core.mpr

import android.os.Bundle
import android.system.Os
import android.util.Log
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import com.noryan.nebulos.api.NebulosCoreHost
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.System
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.api.ui.UiOptions
import com.noryan.nebulos.recomp.RecompGameFiles
import com.noryan.nebulos.recomp.RecompInput
import com.noryan.nebulos.recomp.RecompSaveData
import com.noryan.nebulos.recomp.RecompSession
import com.noryan.recompsdl.RecompPad
import com.noryan.recompsdl.SDLActivity
import java.io.File
import java.util.zip.ZipInputStream

/**
 * The Metroid Prime Remastered game screen (`:mpr` process): SDL's activity around PrimeRecomp's runtime (libmpr_main.so). Nebulos owns the loading screen,
 * the Back menu, notices and errors through [NebulosCoreHost], and the physical controller (router -> [RecompSession] -> SDL virtual gamepad).
 */
class MprActivity : SDLActivity() {
    private lateinit var session: RecompSession
    private var hooks: NebulosCoreHost.Hooks? = null

    /** SDL3 is part of the runtime's library. */
    override fun getLibraries(): Array<String> = arrayOf("shaderc_shared", "mpr_main")

    override fun onCreate(savedInstanceState: Bundle?) {
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        // Only the Nebulos virtual pad (vendor 0x5243 / product 0x0001) may become a gamepad: real controllers are consumed by Nebulos's InputRouter.
        env("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x5243/0x0001")
        env("SDL_JOYSTICK_HIDAPI", "0")
        env("SDL_ACCELEROMETER_AS_JOYSTICK", "0")
        env("SDL_ANDROID_TRAP_BACK_BUTTON", "1")
        env("LARECOMP_NATIVE_LIB_DIR", applicationInfo.nativeLibraryDir)
        env("LARECOMP_VK_DRIVER", installDriver()?.absolutePath.orEmpty())
        // Debugging aid: KEY=VALUE lines in <external files>/runtime-env-mpr.txt become environment variables of the runtime
        runCatching { File(getExternalFilesDir(null), "runtime-env-mpr.txt").takeIf { it.isFile }?.readLines()?.forEach { l -> l.split("=", limit = 2).takeIf { it.size == 2 && it[0].isNotBlank() }?.let { env(it[0].trim(), it[1].trim()) } } }
        SaveRoot.adopt(intent)
        super.onCreate(savedInstanceState)
        if (mBrokenLibraries) return
        immersive()
        session = RecompSession(this, MprCore.STATE_UNAVAILABLE_REASON, ::byPosition)
        val h = NebulosCoreHost.install(this, session, System.SWITCH, UiOptions(title = intent.getStringExtra("nebulos.title") ?: MprCore.GAME_TITLE, loadingTimeoutMs = 60 * 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        h.setLoadingText("Starting Metroid Prime Remastered")
        h.setTargetFps(60)
        try { RecompPad.nativeStart() } catch (t: Throwable) { Log.e(TAG, "virtual pad: $t") }
    }

    /**
     * The face buttons by where they sit, as a PC controller reaches this runtime: it jumps with the bottom button on every controller, confirms menus by the
     * printed label and draws Xbox button icons - all of which match the Nova (A at the bottom, B right, X left, Y top).
     */
    private fun byPosition(pad: Pad): Int? = when (pad) {
        Pad.A -> RecompInput.SOUTH
        Pad.B -> RecompInput.EAST
        Pad.X -> RecompInput.WEST
        Pad.Y -> RecompInput.NORTH
        else -> RecompInput.button(pad)
    }

    /** The bundled Turnip driver (recomp-common's `eden_turnip_driver.zip`, MIT) unpacked into the app's own storage; null = the system's driver. */
    private fun installDriver(): File? = runCatching {
        val dir = File(filesDir, "mpr-driver").also { it.mkdirs() }
        val lib = File(dir, DRIVER_LIB)
        val want = packageManager.getPackageInfo(packageName, 0).lastUpdateTime   // (again after an app update: the asset may have changed)
        val stamp = File(dir, ".source")
        if (!lib.isFile || !stamp.isFile || stamp.readText() != want.toString()) {
            ZipInputStream(assets.open(DRIVER_ASSET)).use { z ->
                while (true) {
                    val e = z.nextEntry ?: break
                    if (e.name == DRIVER_LIB) lib.outputStream().use { z.copyTo(it) }
                }
            }
            stamp.writeText(want.toString())
        }
        lib.takeIf { it.isFile }
    }.onFailure { Log.e(TAG, "driver setup failed: $it") }.getOrNull()

    /** Runs on SDL's thread right before the runtime starts: make sure the game files are there (first launch: extract them), set the data root. */
    override fun main() {
        val h = hooks
        try {
            val prepared = RecompGameFiles.ensure(
                this, "mpr", MprCore.TITLE_ID, intent.getStringExtra(MprCore.EXTRA_ROM_PATH).orEmpty(), { v -> if (v.trim() == "1.0.0") "" else null },
                MprCore.GAME_TITLE, dumper = MprXciDump,
            ) { f, text -> runOnUiThread { if (f.isNaN()) h?.setLoadingText(text) else h?.setLoadingProgress(f, text) } }
            RecompSaveData.link(this, "mpr", prepared.dataRoot)   // the game's saves live in the _Nebulos folder (symlinked into the data root)
            env("LARECOMP_LOG_DIR", File(getExternalFilesDir(null), "mpr-log").apply { mkdirs() }.absolutePath)   // primerecomp.log, readable over USB
            env("LARECOMP_DATA_ROOT", prepared.dataRoot.absolutePath)
            Log.i(TAG, "game ${prepared.displayVersion}, data root ${prepared.dataRoot}")
        } catch (f: RecompGameFiles.Failure) {
            Log.e(TAG, "prepare failed: ${f.message}")
            runOnUiThread { h?.error(f.title, f.message ?: "Could not prepare the game files.", fatal = true) }
            Thread.sleep(Long.MAX_VALUE)
        } catch (t: Throwable) {
            Log.e(TAG, "prepare crashed", t)
            runOnUiThread { h?.error(MprCore.GAME_TITLE, "Could not prepare the game files: $t", fatal = true) }
            Thread.sleep(Long.MAX_VALUE)
        }
        runOnUiThread { h?.setLoadingText("Starting Metroid Prime Remastered"); h?.onGameReadyAfterPicture(settleMs = 500) }
        super.main()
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
        runCatching { RecompPad.nativeReleaseAll() }
        super.onPause()
    }

    override fun onDestroy() {
        hooks?.onDestroy()
        super.onDestroy()
    }

    private companion object {
        const val TAG = "MprActivity"
        const val DRIVER_ASSET = "eden_turnip_driver.zip"
        const val DRIVER_LIB = "libvulkan_freedreno.so"
    }
}
