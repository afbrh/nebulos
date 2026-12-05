package com.noryan.nebulos.core.sly

import android.app.Activity
import android.app.ActivityManager
import android.content.Context
import android.content.Intent
import android.graphics.Color
import android.os.Bundle
import android.util.Log
import android.view.Gravity
import android.view.KeyEvent
import android.widget.TextView
import java.io.File
import java.util.zip.ZipInputStream
import org.json.JSONObject

/**
 * The Nebulos side of the Sly core: a thin "trampoline". SafeHouse's own launcher program runs without its window (`DirectActivity`, process `:slydirect`) with the arguments
 * `--install <disc>` (first launch of a game: its extractor converts the disc into the app's private storage) and then `--play <game>` (starts the game's activity, `:slygame`,
 * and ends when the game does). This activity prepares the Turnip driver SafeHouse needs on Adreno (the stock driver draws a black screen), starts those two steps and
 * closes when the game process is gone, so Nebulos is back in front.
 *
 * Android delivers no result for an activity in another task, so the steps are followed by watching the app's processes and SafeHouse's installation record.
 */
class SlyActivity : Activity() {
    private lateinit var status: TextView
    private val game get() = intent.getStringExtra(SlyCore.EXTRA_GAME) ?: "sly1"
    @Volatile private var finished = false

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        status = TextView(this).apply {
            setTextColor(Color.WHITE); textSize = 20f; gravity = Gravity.CENTER; setBackgroundColor(Color.BLACK)
            text = "Starting ${SlyCore.TITLES[game] ?: "Sly"}"
        }
        setContentView(status)
        Thread({ run() }, "sly-trampoline").start()
    }

    private fun say(text: String) = runOnUiThread { status.text = text }

    private fun run() {
        try {
            prepareDriver()
            val rom = intent.getStringExtra(SlyCore.EXTRA_ROM_PATH).orEmpty()
            if (!installed(game)) {
                if (!File(rom).isFile) return fail("The disc image was not found: $rom")
                say("Installing ${SlyCore.TITLES[game]} from your disc (first launch only, a few minutes)")
                start(arrayOf("--install", rom))
                waitFor { !alive(":slydirect") || installed(game) }
                // the launcher closes itself when the install ends: give its process a moment to go
                waitFor(10_000) { !alive(":slydirect") }
                if (!installed(game)) return fail("The installation did not finish: the Nova needs about 6 GB free (Sly 2: 5 GB, Sly 3: 4 GB) in the app's storage, and the disc image must be the right game.")
            }
            say("Starting ${SlyCore.TITLES[game]}")
            start(arrayOf("--play", game))
            // the game's process appears a moment after the launcher's
            val began = System.currentTimeMillis()
            while (!finished) {
                if (alive(":slygame")) break
                if (!alive(":slydirect") && System.currentTimeMillis() - began > 15_000) return finish2()
                Thread.sleep(300)
            }
            waitFor { !alive(":slygame") && !alive(":slydirect") }
        } catch (t: Throwable) {
            Log.e(TAG, "failed", t)
            return fail("Could not start the game: $t")
        }
        finish2()
    }

    private fun start(args: Array<String>) = runOnUiThread {
        startActivity(Intent().setClassName(this, "org.safehouse.android.DirectActivity").putExtra("arguments", args).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_CLEAR_TASK))
    }

    private fun waitFor(timeoutMs: Long = Long.MAX_VALUE, cond: () -> Boolean) {
        val end = if (timeoutMs == Long.MAX_VALUE) Long.MAX_VALUE else System.currentTimeMillis() + timeoutMs
        Thread.sleep(1500)
        while (!finished && !cond() && System.currentTimeMillis() < end) Thread.sleep(500)
    }

    private fun alive(suffix: String): Boolean {
        val am = getSystemService(Context.ACTIVITY_SERVICE) as ActivityManager
        return am.runningAppProcesses?.any { it.processName.endsWith(suffix) } == true
    }

    private fun installed(game: String): Boolean =
        File(filesDir, "share/SafeHouse/installations/$game/installation.json").isFile ||
            File(filesDir, "share/SafeHouse/installations/$game").listFiles()?.any { File(it, "installation.json").isFile } == true

    private fun fail(message: String) {
        Log.e(TAG, message)
        say(message + "\n\nPress Back to return.")
    }

    private fun finish2() { finished = true; runOnUiThread { finish() } }

    /**
     * SafeHouse draws with Vulkan and the stock Adreno driver gives a black screen on the Nova; it loads a driver package (Mesa Turnip) from `files/drivers/<id>/`, chosen in
     * `drivers/selected.txt` ("<id>\n<library>\n<name>\n"). Nebulos bundles Eden's Turnip build (recomp-common asset `eden_turnip_driver.zip`): unpacked here once.
     */
    private fun prepareDriver() {
        runCatching {
            val sel = File(filesDir, "drivers/selected.txt")
            val zipBytes = assets.open(DRIVER_ASSET).use { it.readBytes() }
            var meta: JSONObject? = null
            val files = HashMap<String, ByteArray>()
            ZipInputStream(zipBytes.inputStream()).use { z ->
                while (true) {
                    val e = z.nextEntry ?: break
                    if (e.isDirectory) continue
                    files[e.name.substringAfterLast('/')] = z.readBytes()
                }
            }
            meta = files["meta.json"]?.let { JSONObject(String(it)) } ?: return
            val lib = meta.optString("libraryName")
            val id = ("nebulos-" + meta.optString("name", "turnip") + "-" + meta.optString("driverVersion")).replace(Regex("[^A-Za-z0-9._-]+"), "-").trim('-')
            val dir = File(filesDir, "drivers/$id")
            if (!File(dir, lib).isFile || File(dir, lib).length() != files[lib]?.size?.toLong()) {
                dir.mkdirs()
                files.forEach { (n, b) -> File(dir, n).writeBytes(b) }
            }
            val name = (meta.optString("name") + " " + meta.optString("driverVersion")).trim()
            val want = "$id\n$lib\n$name\n"
            if (!sel.isFile || sel.readText() != want) { sel.parentFile?.mkdirs(); sel.writeText(want) }
        }.onFailure { Log.e(TAG, "driver setup failed: $it") }
    }

    override fun onKeyDown(keyCode: Int, event: KeyEvent?): Boolean {
        if (keyCode == KeyEvent.KEYCODE_BACK) { finished = true; finish(); return true }
        return super.onKeyDown(keyCode, event)
    }

    override fun onDestroy() { finished = true; super.onDestroy() }

    private companion object {
        const val TAG = "SlyActivity"
        const val DRIVER_ASSET = "eden_turnip_driver.zip"
    }
}
