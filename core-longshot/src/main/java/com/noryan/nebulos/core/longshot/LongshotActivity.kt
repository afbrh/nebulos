package com.noryan.nebulos.core.longshot

import android.os.Bundle
import android.system.Os
import android.util.Log
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import com.noryan.nebulos.api.NebulosCoreHost
import com.noryan.nebulos.api.StagedGameLibrary
import com.noryan.nebulos.api.System
import com.noryan.nebulos.api.ui.UiOptions
import dev.longshot.sdl.SDLActivity
import java.io.File

/**
 * The Switch 2 Ocarina of Time game screen (`:longshot` process): SDL's activity around the recompiled game (libls_main.so, with
 * liblongshot_vk.so). Nebulos owns the loading screen, the Back menu, notices, errors and the physical controller (router ->
 * [LongshotSession] -> the SDL virtual gamepad). The graphics driver is the app's own Turnip with user memory import.
 */
class LongshotActivity : SDLActivity() {
    private lateinit var session: LongshotSession
    private var hooks: NebulosCoreHost.Hooks? = null
    private var gameDir: File? = null
    private var userDir: File? = null

    /**
     * The game's library (ls_main) holds code translated from the player's game, so the APK does not carry it: the Mac builder made it ([StagedGameLibrary]).
     * SDL3 and the glue are the app's own.
     */
    override fun getLibraries(): Array<String> {
        StagedGameLibrary.load(this, LongshotCore.id, "ls_main", LongshotCore.ENGINE_ID, LongshotCore.GAME_TITLE)?.let { throw UnsatisfiedLinkError(it) }
        return arrayOf("SDL3ls", "ls_glue")
    }

    /** SDL starts the game from the library loaded above (the app's own private copy). */
    override fun getMainSharedObject(): String = StagedGameLibrary.file(this, LongshotCore.id, "ls_main").absolutePath

    /** The manifest's landscape stays: SDL would turn a resizable window to whatever way the user lets screens turn. */
    override fun setOrientationBis(w: Int, h: Int, resizable: Boolean, hint: String?) {}

    /** Called on SDL's game thread. Without the game's files the game thread waits while the error is on screen. */
    override fun getArguments(): Array<String> {
        val game = gameDir
        if (game == null) { Thread.sleep(Long.MAX_VALUE) }
        val driver = driverDir()
        if (!LongshotNative.prepare(game!!.path, File(userDir, "run.log").path, applicationInfo.nativeLibraryDir + "/", driver.path + "/", DRIVER))
            Log.e(TAG, "the game folder or the graphics driver did not load")
        return arrayOf("image.bin", "--romfs", "romfs", "--user", userDir!!.path)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        val rom = intent.getStringExtra(LongshotCore.EXTRA_ROM_PATH).orEmpty()
        // Only the Nebulos virtual pad (vendor 0x5243 / product 0x0001) may become a gamepad: real controllers are consumed by Nebulos's InputRouter.
        env("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", "0x5243/0x0001")
        env("SDL_JOYSTICK_HIDAPI", "0")
        env("SDL_ACCELEROMETER_AS_JOYSTICK", "0")
        // Desktop parts that would start other programs.
        env("HOS_CRASH_WATCH", "0")
        env("HOS_FPS_MAX", "60")        // never faster than 60 frames a second
        env("HOS_MOVIE_PACE", "0")      // and not even for the movies: the game would otherwise run its frame loop at 240 while a movie plays
        env("HOS_DISCORD", "0")
        // Memory: the Nova gives one app about 8 GB (README-longshot.md).
        env("LONGSHOT_TRIM_TEX_KB", "64")
        env("RX_VK_CAP_SPARE_MB", "32")
        env("RX_VK_TARGET_POOL_MB", "128")
        // shader and pipeline caches on the internal storage (the game folder's card is slow to write)
        env("LONGSHOT_CACHE_DIR", File(getExternalFilesDir(null) ?: filesDir, "longshot-cache").also { it.mkdirs() }.path)
        com.noryan.nebulos.api.save.SaveRoot.adopt(intent)
        userDir = com.noryan.nebulos.api.save.SaveRoot.coreSubDir(this, "longshot", "user").also { it.mkdirs() }
        val data = dataDir(rom)
        val problem = if (File(data, "image.bin").isFile && File(data, "romfs").isDirectory) null
                      else "The game's files are not on the card yet:\n${data.path}\n(they are prepared on the Mac)."
        if (problem == null) {
            gameDir = data
            File(data, "cache").mkdirs()
            // the game's small files, kept on the internal storage (the card's large blocks would double them): Longshot's mod overlay
            File(getExternalFilesDir(null) ?: filesDir, "longshot-small/mods").takeIf { it.isDirectory }?.let { env("HOS_MODS", it.path) }
            writeDefaultOptions()
            // test switches: KEY=VALUE lines in <game files>/env.txt
            File(data, "env.txt").takeIf { it.isFile }?.readLines()?.forEach { line ->
                val i = line.indexOf('=')
                if (i > 0 && !line.startsWith("#")) env(line.substring(0, i).trim(), line.substring(i + 1).trim())
            }
        }
        super.onCreate(savedInstanceState)
        immersive()
        session = LongshotSession(this, LongshotCore.STATE_UNAVAILABLE_REASON)
        val h = NebulosCoreHost.install(this, session, System.SWITCH2, UiOptions(title = intent.getStringExtra("nebulos.title") ?: LongshotCore.GAME_TITLE, loadingTimeoutMs = 10 * 60_000L))
        hooks = h
        session.onNotice = { h.notice(it) }
        h.setTargetFps(60)
        h.setLoadingText("Starting Ocarina of Time")
        if (problem != null) { h.error(LongshotCore.GAME_TITLE, problem, fatal = true); return }
        window.decorView.postDelayed({
            try { LongshotPad.nativeStart() } catch (t: Throwable) { Log.e(TAG, "virtual pad: $t") }
            h.onGameReadyAfterPicture(settleMs = 1500)
        }, 3000)
    }

    /** The prepared files: `Nebulos-gamedata/oot-switch2` on the volume that holds the ROM. */
    private fun dataDir(rom: String): File {
        val volume = Regex("^(/storage/[^/]+)/").find(rom)?.groupValues?.get(1)?.let { File(it) }
        val base = if (volume != null && volume.isDirectory && volume.canWrite()) File(volume, "Nebulos-gamedata")
                   else File(getExternalFilesDir(null) ?: filesDir, "longshot-gamedata")
        return File(base, "oot-switch2")
    }

    /** The driver in the app's own storage (adrenotools loads it from there), replaced when the app brings another. */
    private fun driverDir(): File {
        val dir = File(filesDir, "ls_turnip").also { it.mkdirs() }
        val target = File(dir, DRIVER)
        val installed = File(dir, "installed")
        val build = packageManager.getPackageInfo(packageName, 0).lastUpdateTime.toString()
        if (!target.isFile || !installed.isFile || installed.readText() != build) {
            assets.open("ls_turnip/$DRIVER").use { input -> target.outputStream().use { input.copyTo(it) } }
            installed.writeText(build)
        }
        return dir
    }

    /** The first start's settings, then the game's own menu keeps them: the Nova's 4:3 screen at its own size, the lightest preset. */
    private fun writeDefaultOptions() {
        val ini = File(userDir, "longshot_options.ini")
        if (ini.exists()) return
        ini.writeText(
            listOf(
                "quality_preset=1", "ultrawide=1", "output_res=1280x960", "handheld_profile=0", "dlss=0", "resolution=6",
                "fullscreen=1", "vsync=0", "upscaling=0", "shadow_resolution=0", "frame_rate_cap=0", "fps_counter=1", "discord_status=0",
            ).joinToString("\n", postfix = "\n"),
        )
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
        runCatching { LongshotPad.nativeReleaseAll() }
        super.onPause()
    }

    override fun onDestroy() {
        hooks?.onDestroy()
        super.onDestroy()
        // The game owns global state, threads and a fixed address range: a fresh process on each launch.
        android.os.Process.killProcess(android.os.Process.myPid())
    }

    private companion object { const val TAG = "LongshotActivity"; const val DRIVER = "libvulkan_freedreno.so" }
}
