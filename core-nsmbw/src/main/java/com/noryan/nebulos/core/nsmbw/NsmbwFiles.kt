package com.noryan.nebulos.core.nsmbw

import android.content.Context
import java.io.File

/**
 * The game's folders and first-launch preparation (off the main thread): the files the runtime wants beside itself, the disc extracted from the user's image
 * (libnodtool.so, run as a program: nod's own extractor), and Config.toml.
 *
 *   files/nsmbw/exe   dsp_coef.bin and the two start-up seeds (NSMBW_EXE_DIR)
 *   files/nsmbw/data  the runtime's data folder (XDG_DATA_HOME/WiiCompiled: Config.toml, NAND = the game's saves, nsmbw_data caches)
 *   files/nsmbw/disc  the extracted disc: sys + files (about 340 MB)
 */
object NsmbwFiles {
    class Failure(message: String) : Exception(message)
    class Game(val exe: File, val dataHome: File, val disc: File)

    fun root(ctx: Context) = File(ctx.filesDir, "nsmbw")

    /**
     * Called on the main thread BEFORE the game library is loaded: the runtime reads its settings once, when the library loads (a static initialiser), so the
     * data folder, its environment and Config.toml must already be in place. The disc is extracted later ([prepare]) into the folder Config.toml names.
     */
    fun early(ctx: Context): Game {
        val root = root(ctx).apply { mkdirs() }
        val exe = File(root, "exe").apply { mkdirs() }
        val data = File(root, "data").apply { mkdirs() }
        val disc = File(root, "disc")
        writeConfig(File(data, "WiiCompiled"), disc)
        return Game(exe, data, disc)
    }

    fun prepare(ctx: Context, image: File, progress: (Float, String) -> Unit): Game {
        val root = root(ctx).apply { mkdirs() }
        val exe = File(root, "exe").apply { mkdirs() }
        val data = File(root, "data").apply { mkdirs() }
        val disc = File(root, "disc")
        progress(0.02f, "Preparing files")
        // the seeds ride in the app; a new app version replaces them
        val stamp = File(exe, ".app")
        val appStamp = ctx.packageManager.getPackageInfo(ctx.packageName, 0).lastUpdateTime.toString()
        if (!stamp.isFile || stamp.readText() != appStamp || !File(exe, "dsp_coef.bin").isFile) {
            copyAssets(ctx, "nsmbw", exe)
            stamp.writeText(appStamp)
        }
        if (!hasDisc(disc)) {
            if (!image.isFile) throw Failure("The disc image is missing: ${image.path}")
            progress(0.05f, "Reading the disc (first launch)")
            val tool = File(ctx.applicationInfo.nativeLibraryDir, "libnodtool.so")
            if (!tool.isFile) throw Failure("The disc extractor is missing from the app.")
            val staging = File(root, "disc.part").also { it.deleteRecursively() }
            val p = ProcessBuilder(tool.path, "extract", "-q", image.absolutePath, staging.absolutePath).redirectErrorStream(true).start()
            val out = p.inputStream.bufferedReader().readText()
            if (p.waitFor() != 0) { staging.deleteRecursively(); throw Failure("Could not read the disc: ${out.trim().take(200)}") }
            disc.deleteRecursively()
            if (!staging.renameTo(disc)) throw Failure("Could not store the disc contents.")
        }
        progress(0.9f, "Checking the disc")
        checkDisc(disc)
        writeConfig(File(data, "WiiCompiled"), disc)
        return Game(exe, data, disc)
    }

    /** Copies an assets folder (and its sub-folders) to [to]. */
    private fun copyAssets(ctx: Context, from: String, to: File) {
        val names = ctx.assets.list(from).orEmpty()
        if (names.isEmpty()) {   // a file
            to.parentFile?.mkdirs()
            ctx.assets.open(from).use { i -> to.outputStream().use { o -> i.copyTo(o) } }
            return
        }
        to.mkdirs()
        for (n in names) copyAssets(ctx, "$from/$n", File(to, n))
    }

    private fun hasDisc(d: File) = File(d, "sys/fst.bin").isFile && File(d, "files").isDirectory

    /** SMNE01, revision 2: the one the library is built for. */
    private fun checkDisc(d: File) {
        val h = File(d, "sys/boot.bin").inputStream().use { it.readNBytes(8) }
        val id = String(h, 0, 6)
        val rev = h[7].toInt() and 0xFF
        if (id != "SMNE01" || rev != 2) throw Failure("This build runs the USA disc, revision 2 (found $id revision $rev).")
    }

    /** The settings the runtime reads. 4:3 (widescreen off): the Wii's own picture, which is what the Nova's screen is. */
    private fun writeConfig(dir: File, disc: File) {
        dir.mkdirs()
        File(dir, "Config.toml").writeText(
            """
            # NSMBWCompiled configuration (written by Nebulos at each launch)
            [video]
            widescreen = false
            resolution_multiplier = 1.0
            frame_interpolation_fps = 0
            display_mode = "fullscreen"
            graphics_api = "auto"
            skip_unready_pipelines = true
            disable_copy_filter = true
            show_fps = false
            texture_replacements = false
            texture_dumps = false

            [audio]
            volume = 1.0
            music_volume = 1.0
            sound_effects_volume = 1.0
            ui_volume = 1.0
            voices_volume = 1.0
            muted = false
            mix_worker = true

            [network]
            enabled = false

            [paths]
            dvd_root = "${disc.absolutePath}"
            """.trimIndent() + "\n"
        )
    }
}
