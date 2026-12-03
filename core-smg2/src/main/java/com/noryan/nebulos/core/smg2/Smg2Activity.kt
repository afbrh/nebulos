package com.noryan.nebulos.core.smg2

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
import com.noryan.nebulos.recomp.RecompSaveData
import dev.smg2.aurora.AuroraSurface
import dev.smg2.sdl.SDLActivity
import dev.smg2.sdl.SDLSurface
import java.io.File
import java.util.concurrent.CountDownLatch

/**
 * The Super Mario Galaxy 2 game screen (`:smg2` process): SDL3's activity around Astral Italian's native library (Aurora/Dawn on Vulkan + the game). Nebulos owns the loading screen
 * (with the first-launch disc extraction progress), the Back menu, notices and errors ([NebulosCoreHost]) and the physical controller (router -> [Smg2Session] -> the SDL virtual gamepad in
 * libnebula_smg2.so). The game folder is `files/smg2` (internal) and `native-dumps/SB4E01` (the extracted disc); saves, settings and logs live in `_Nebulos/smg2-core`.
 *
 * Start order: SDL's thread asks [getArguments] before it starts the game; that call waits until [prepare] (own thread) has read the disc (the first time) and set the environment the native
 * entry reads. The loading screen shows that progress.
 */
class Smg2Activity : SDLActivity() {
    private lateinit var session: Smg2Session
    private var hooks: NebulosCoreHost.Hooks? = null
    private val ui = Handler(Looper.getMainLooper())
    private val ready = CountDownLatch(1)
    @Volatile private var failed = false

    /** The game's library is not in the APK: the Mac builder compiled it ([StagedGameLibrary]). */
    override fun getLibraries(): Array<String> {
        StagedGameLibrary.load(this, Smg2Core.id, "nebula_smg2", Smg2Core.ENGINE_ID, Smg2Core.GAME_TITLE)?.let { throw UnsatisfiedLinkError(it) }
        return arrayOf()
    }

    /** SDL starts the game from the library [getLibraries] loaded (the app's own private copy). */
    override fun getMainSharedObject(): String = StagedGameLibrary.file(this, Smg2Core.id, "nebula_smg2").absolutePath

    // Aurora presents through its own surface, which is where the WebGPU swapchain attaches.
    override fun createSDLSurface(context: android.content.Context): SDLSurface = AuroraSurface(context)

    override fun onCreate(savedInstanceState: Bundle?) {
        window.addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        // Only the Nebulos virtual pad (vendor 0x5243 / product 0x0001) may become a gamepad: real controllers are consumed by Nebulos's InputRouter.
        env("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x5243/0x0001")
        env("SDL_JOYSTICK_HIDAPI", "0")
        env("SDL_ACCELEROMETER_AS_JOYSTICK", "0")
        SaveRoot.adopt(intent)
        super.onCreate(savedInstanceState)
        if (mBrokenLibraries) return
        immersive()
        session = Smg2Session(this, Smg2Core.STATE_UNAVAILABLE_REASON)
        val h = NebulosCoreHost.install(this, session, System.WII, UiOptions(title = intent.getStringExtra("nebulos.title") ?: Smg2Core.GAME_TITLE, loadingTimeoutMs = 15 * 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        h.setTargetFps(60)
        h.setLoadingText("Starting Super Mario Galaxy 2")
        try { Smg2Pad.nativeStart() } catch (t: Throwable) { Log.e(TAG, "virtual pad: $t") }
        val rom = intent.getStringExtra(Smg2Core.EXTRA_ROM_PATH).orEmpty()
        Thread({ prepare(h, rom) }, "smg2-prepare").start()
    }

    /** Off the main thread: folders and environment -> (first launch) extraction of the disc -> release SDL's thread. */
    private fun prepare(h: NebulosCoreHost.Hooks, rom: String) {
        fun fail(msg: String) {
            failed = true
            ui.post { h.error(Smg2Core.GAME_TITLE, msg, fatal = true) }
            // SDL's thread stays parked in getArguments: the game never starts
        }
        try {
            val files = Smg2Files.prepareFolders(this)
            val game = Smg2Files.gameDir(this)
            if (!Smg2Files.isExtracted(game)) {
                val romFile = File(rom)
                if (!romFile.isFile) return fail("The disc image was not found: $rom")
                ui.post { h.setLoadingProgress(0f, "Checking the disc") }
                val problem = Smg2Native.nativeProbe(rom)
                if (problem.isNotEmpty()) return fail(problem)
                game.deleteRecursively()   // a half-finished earlier attempt: the importer needs an absent or empty folder
                game.parentFile?.mkdirs()
                val free = game.parentFile?.usableSpace ?: Long.MAX_VALUE
                if (free < 3L * 1024 * 1024 * 1024) return fail("Not enough free space to read the disc (about 3 GB are needed, ${free / (1024 * 1024)} MB are free).")
                val t0 = android.os.SystemClock.elapsedRealtime()
                var lastSecond = -1L
                val result = Smg2Native.nativeImport(rom, game.absolutePath) { fraction, name ->
                    val secs = (android.os.SystemClock.elapsedRealtime() - t0) / 1000
                    if (secs != lastSecond) {
                        lastSecond = secs
                        ui.post { h.setLoadingProgress(fraction.coerceIn(0f, 0.99f), "First launch: reading the disc (one time only), ${(fraction * 100).toInt()}%") }
                    }
                    !failed
                }
                if (result.isNotEmpty()) {
                    game.deleteRecursively()
                    return fail("Reading the disc failed: $result")
                }
                Smg2Files.markExtracted(game)
                Log.i(TAG, "disc extracted in ${(android.os.SystemClock.elapsedRealtime() - t0) / 1000}s")
            }
            env("PETARI_GAME_DIR", game.absolutePath)
            env("ASTRAL_SUPPORT_DIR", files.support.absolutePath)
            env("PETARI_CACHE_DIR", files.cache.absolutePath)
            // debugging aid: KEY=VALUE lines in <external files>/runtime-env-smg2.txt become environment variables of the game (PETARI_* switches)
            runCatching {
                File(getExternalFilesDir(null), "runtime-env-smg2.txt").takeIf { it.isFile }?.readLines()?.forEach { l ->
                    val i = l.indexOf('=')
                    if (i > 0 && !l.trimStart().startsWith("#")) env(l.substring(0, i).trim(), l.substring(i + 1).trim())
                }
            }
            // 4:3 and the button layout, in whichever user folder the game will read
            Smg2Files.applySettings(File(Os.getenv("ASTRAL_SUPPORT_DIR") ?: files.support.absolutePath))
            // The system Adreno driver rejects most of the game's pipelines ("Failed to link shaders"); Turnip takes them all. PETARI_TURNIP=0: the system driver.
            if (Os.getenv("PETARI_TURNIP") != "0" && loadTurnip()) {
                env("PETARI_ANDROID_SKIP_SPECIALIZED", Os.getenv("PETARI_ANDROID_SKIP_SPECIALIZED") ?: "0")   // the port's own pipelines work on Turnip
                env("PETARI_UBERSHADER", Os.getenv("PETARI_UBERSHADER") ?: "0")   // not needed then, and Turnip 26.2-R8 segfaults compiling one of its variants
            } else {
                env("PETARI_UBERSHADER", Os.getenv("PETARI_UBERSHADER") ?: "all")   // the system driver rejects the specialised textured GX pipelines
            }
            ui.post { h.setLoadingText("Starting Super Mario Galaxy 2") }
            ready.countDown()
            ui.post { h.onGameReadyAfterPicture(settleMs = 1500) }
        } catch (t: Throwable) {
            Log.e(TAG, "prepare failed", t)
            fail("Could not prepare the game: ${t.message ?: t}")
        }
    }

    /** The open-source Adreno driver (Turnip) bundled with Nebulos (Eden's asset, as the Switch cores use it), unpacked into this core's own folder. On any failure the system driver stays. */
    private fun loadTurnip(): Boolean {
        return runCatching {
            val dir = File(filesDir, "smg2-driver").apply { deleteRecursively(); mkdirs() }
            java.util.zip.ZipInputStream(assets.open(DRIVER_ASSET)).use { z ->
                while (true) {
                    val e = z.nextEntry ?: break
                    if (e.isDirectory || e.name.contains('/') || e.name.contains("..")) continue
                    File(dir, e.name).outputStream().use { o -> z.copyTo(o) }
                }
            }
            val library = org.json.JSONObject(File(dir, "meta.json").readText()).getString("libraryName")
            val libs = applicationInfo.nativeLibraryDir
            val shim = File(filesDir, "smg2-vkshim").apply { mkdirs() }
            File(libs, "libsmg2_vkshim.so").copyTo(File(shim, "libvulkan.so"), overwrite = true)
            val tmp = File(filesDir, "smg2-driver-tmp").apply { mkdirs() }
            val error = Smg2Native.nativeLoadDriver(dir.path + "/", library, "$libs/", tmp.path + "/", shim.path + "/")
            Log.i(TAG, if (error.isEmpty()) "turnip: $library loaded" else "turnip: $error")
            error.isEmpty()
        }.getOrElse { Log.e(TAG, "turnip: $it"); false }
    }

    /** SDL's thread, before the game starts: waits for [prepare]. The native entry reads the game folder, support folder and cache folder from the environment. */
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
        return true // no raw key ever reaches SDL: controller input arrives through the virtual pad only
    }

    override fun dispatchGenericMotionEvent(ev: MotionEvent): Boolean {
        if (hooks?.dispatchMotion(ev) == true) return true
        if (ev.source and (InputDevice.SOURCE_JOYSTICK or InputDevice.SOURCE_GAMEPAD or InputDevice.SOURCE_DPAD) != 0) return true
        return super.dispatchGenericMotionEvent(ev)
    }

    override fun onPause() {
        hooks?.onPause()
        runCatching { Smg2Pad.nativeReleaseAll() }
        super.onPause()
    }

    override fun onDestroy() {
        hooks?.onDestroy()
        super.onDestroy()
        // The port owns global state and threads: a fresh process on each launch.
        android.os.Process.killProcess(android.os.Process.myPid())
    }

    private companion object {
        const val TAG = "Smg2Activity"
        const val DRIVER_ASSET = "eden_turnip_driver.zip"
    }
}
