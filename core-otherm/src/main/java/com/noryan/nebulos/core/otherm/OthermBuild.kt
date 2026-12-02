package com.noryan.nebulos.core.otherm

import android.app.ActivityManager
import android.content.Context
import android.os.SystemClock
import android.util.Log
import com.noryan.nebulos.recomp.RecompGameFiles
import java.io.File
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicLong
import java.util.concurrent.atomic.AtomicReference
import java.util.zip.ZipInputStream
import kotlin.concurrent.thread

/**
 * Builds the game library on the device from the player's own disc. The app holds no game code: it holds the port's engine as one relocatable
 * object, a translator (PowerPC -> C++), Clang and LLD, and the headers the translated code includes (assets `otherm_kit.zip`, made by
 * otherm-src/tools/ondevice/make_kit.py). On the first launch, and again whenever an app update changes the kit:
 *
 *  1. the translator reads `sys/main.dol` and `files/rel/Release/game.rel` of the unpacked disc and writes the game as C++,
 *  2. Clang compiles it, several files at once,
 *  3. LLD links it with the engine into `<files>/otherm/game/libotherm_main.so`, which [OthermActivity] loads.
 *
 * The work folder (`<files>/otherm/build`, about 1 GB while building) is removed afterwards. A build cut short continues where it stopped:
 * the translation and every finished object are kept.
 */
object OthermBuild {
    private const val TAG = "OthermBuild"
    private const val NEEDED_BYTES = 1_600_000_000L
    /** Memory one compile can take (the largest translated files reach about 650 MB in the code generator). */
    private const val BYTES_PER_JOB = 750_000_000L
    private const val BYTES_KEPT_FREE = 1_500_000_000L

    private fun fail(msg: String): Nothing = throw RecompGameFiles.Failure(OthermCore.GAME_TITLE, msg)

    private fun root(ctx: Context) = File(ctx.filesDir, "otherm")
    fun gameLibrary(ctx: Context) = File(root(ctx), "game/libotherm_main.so")
    private fun builtStamp(ctx: Context) = File(root(ctx), "game/kit.txt")
    private fun kitId(ctx: Context) = ctx.assets.open("otherm_kit.txt").bufferedReader().use { it.readText().trim() }

    /** True when the game library for this app's kit is there. */
    fun ready(ctx: Context): Boolean = runCatching {
        gameLibrary(ctx).isFile && builtStamp(ctx).readText().trim() == kitId(ctx)
    }.getOrDefault(false)

    private val running = ConcurrentHashMap.newKeySet<Process>()
    @Volatile private var cancelled = false

    /** Ends the compilers and the translator (the player closed the game mid-build). */
    fun cancel() {
        cancelled = true
        running.forEach { it.destroyForcibly() }
    }

    /**
     * The finished game library the Mac builder put in `<external files>/staged/otherm` (`libotherm_main.so`, and `kit.txt` with this
     * app's kit id and the library's size, written last): moved into the app's private folder when it is for this kit. The Mac makes it
     * from the player's disc in about three minutes; the device would need twelve. Returns whether the library is there now.
     */
    private fun importStaged(ctx: Context): Boolean = runCatching {
        val dir = File(ctx.getExternalFilesDir(null), "staged/otherm")
        val lib = File(dir, "libotherm_main.so")
        val note = File(dir, "kit.txt").takeIf { it.isFile }?.readLines().orEmpty()
        if (!lib.isFile || note.size < 2 || note[0].trim() != kitId(ctx) || note[1].trim().toLongOrNull() != lib.length()) return@runCatching false
        val game = File(root(ctx), "game")
        game.deleteRecursively()
        game.mkdirs()
        val part = File(game, "libotherm_main.so.part")
        lib.inputStream().use { i -> part.outputStream().use { o -> i.copyTo(o) } }
        val library = gameLibrary(ctx)
        if (!part.renameTo(library)) return@runCatching false
        library.setReadOnly()
        builtStamp(ctx).writeText(kitId(ctx))
        File(root(ctx), "build").deleteRecursively()
        dir.deleteRecursively()
        Log.i(TAG, "took in the library the Mac built (${library.length()} bytes)")
        true
    }.getOrDefault(false)

    /** Blocks (call off the main thread) until [gameLibrary] is built from the unpacked disc in [disc]. */
    fun build(ctx: Context, disc: File, progress: (Float, String) -> Unit) {
        if (ready(ctx)) return
        progress(0f, "Taking in the game")
        if (importStaged(ctx) && ready(ctx)) return
        cancelled = false
        val started = SystemClock.elapsedRealtime()
        val kit = kitId(ctx)
        val work = File(root(ctx), "build")
        val text = "Building the game: about 12 minutes, keep this open"
        progress(0f, text)
        // A work folder from another kit is of no use.
        if (File(work, "kit.txt").let { !it.isFile || it.readText().trim() != kit }) work.deleteRecursively()
        File(root(ctx), "game").deleteRecursively()
        work.mkdirs()
        if (work.usableSpace + sizeOf(work) < NEEDED_BYTES) fail("Not enough free space on the internal storage: building the game needs about 1.6 GB.")

        if (!File(work, "kit.txt").isFile) {
            copyKit(ctx, work)
            File(work, "kit.txt").writeText(kit)
        }
        File(work, "tmp").mkdirs()
        val tools = Tools(ctx, work)

        // ---- translate ---------------------------------------------------------------------------------------------
        val translated = File(work, "translated")
        if (!translated.isFile) {
            val translating = "$text\nTranslating the game's program"
            progress(0.02f, translating)
            File(work, "generated").deleteRecursively()
            File(work, "game").mkdirs()
            File(disc, "sys/main.dol").copyTo(File(work, "game/main.dol"), overwrite = true)
            val project = arrayOf("--project", "project/recomp.yml")
            tools.translator("prelink-rel", File(disc, "files/rel/Release/game.rel").absolutePath, "game/otherm_linked.rel")
            // The translator reports nothing on the way: the bar follows the time it takes on the Nova (about 100 s).
            val began = SystemClock.elapsedRealtime()
            val ticker = thread(name = "otherm-translate-progress") {
                try {
                    while (true) {
                        Thread.sleep(1000)
                        progress(0.02f + 0.13f * ((SystemClock.elapsedRealtime() - began) / 110_000f).coerceAtMost(1f), translating)
                    }
                } catch (_: InterruptedException) { }
            }
            try {
                tools.translator("translate-recursive", "0x80006310", *project, "--outdir", "generated/functions",
                    "--output-metadata", "generated/base_translation_output.json",
                    "--production-source-bundle", "generated/base_translation_sources.bin", "--no-function-files", "--prune-stale")
            } finally {
                ticker.interrupt(); ticker.join()
            }
            progress(0.15f, translating)
            tools.translator("generate-data-init", *project)
            tools.translator("emit-build-shards", *project, "--base-metadata", "generated/base_translation_output.json",
                "--base-functions-dir", "generated/functions", "--native-source-dir", "runtime/src",
                "--resumable-functions", "project/resumable_functions.inc", "--out", "generated/build_shards")
            // Only the translator needs these; they are the largest part of its output.
            File(work, "generated/functions").deleteRecursively()
            File(work, "generated/base_translation_sources.bin").delete()
            translated.writeText("done")
        }

        // ---- compile -----------------------------------------------------------------------------------------------
        val obj = File(work, "obj").also { it.mkdirs() }
        progress(0.18f, "$text\nPreparing the compiler")
        for (kind in listOf("shard", "product")) {
            val pch = File(obj, "$kind.pch")
            if (!pch.isFile) {
                val part = File(obj, "$kind.pch.part")
                tools.llvm("clang++", "@args/$kind.rsp", "-x", "c++-header", "runtime/include/otherm_pch.h", "-o", "obj/${part.name}")
                if (!part.renameTo(pch)) fail("Could not write ${pch.name}.")
            }
        }
        fun cpps(dir: String) = File(work, "generated/build_shards/$dir").listFiles { f -> f.name.endsWith(".cpp") }.orEmpty().toList()
        val units = cpps("base_common").map { it to "shard" } +
            (cpps("base_registration") + cpps("base_dispatch") + File(work, "generated/data_sections_init.cpp") +
                File(work, "generated/guest_symbol_table.cpp")).map { it to "product" }
        if (cpps("base_common").isEmpty() || cpps("base_registration").isEmpty()) fail("The translator wrote no program.")
        val total = units.sumOf { it.first.length() }.coerceAtLeast(1)
        val done = AtomicLong()
        val failure = AtomicReference<Throwable?>()
        val jobs = jobs(ctx)
        Log.i(TAG, "compiling ${units.size} files, $jobs at a time")
        val pool = Executors.newFixedThreadPool(jobs)
        // Largest first: the long ones then do not end up alone at the end.
        for ((source, kind) in units.sortedByDescending { it.first.length() }) {
            pool.execute {
                if (failure.get() != null || cancelled) return@execute
                try {
                    val out = File(obj, source.nameWithoutExtension + ".o")
                    if (!out.isFile) {
                        val part = File(obj, out.name + ".part")
                        tools.llvm("clang++", "@args/$kind.rsp", "-Xclang", "-include-pch", "-Xclang", "obj/$kind.pch",
                            "-c", source.relativeTo(work).path, "-o", "obj/${part.name}")
                        if (!part.renameTo(out)) fail("Could not write ${out.name}.")
                    }
                    val n = done.addAndGet(source.length())
                    progress(0.2f + 0.75f * n / total, "$text\nCompiling")
                } catch (t: Throwable) {
                    failure.compareAndSet(null, t)
                }
            }
        }
        pool.shutdown()
        while (!pool.awaitTermination(1, TimeUnit.SECONDS)) { /* a long build */ }
        failure.get()?.let { throw it }
        if (cancelled) fail("The build was stopped.")
        val blobs = File(obj, "data_sections_init_blobs.o")
        tools.llvm("clang", "--target=aarch64-none-linux-android30", "-fPIC", "-c", "generated/data_sections_init_blobs.S", "-o", "obj/${blobs.name}")

        // ---- link --------------------------------------------------------------------------------------------------
        progress(0.96f, "$text\nPutting the game together")
        val objects = obj.listFiles { f -> f.name.endsWith(".o") }.orEmpty().map { "obj/${it.name}" }
            // The registration and dispatch tables before the functions, as in the port's own link.
            .sortedWith(compareBy<String> { it.startsWith("obj/shard_") }.thenBy { it })
        val game = File(root(ctx), "game").also { it.mkdirs() }
        val part = File(work, "libotherm_main.so")
        tools.llvm("ld.lld", "@args/link-head.rsp", *objects.toTypedArray(), "@args/link-tail.rsp", "-o", part.name)
        val library = gameLibrary(ctx)
        if (!part.renameTo(library)) fail("The finished game could not be moved into place.")
        library.setReadOnly()
        File(game, "kit.txt").writeText(kit)
        work.deleteRecursively()
        progress(1f, text)
        Log.i(TAG, "built ${library.length()} bytes in ${(SystemClock.elapsedRealtime() - started) / 1000}s")
    }

    private fun jobs(ctx: Context): Int {
        val memory = ActivityManager.MemoryInfo().also { ctx.getSystemService(ActivityManager::class.java).getMemoryInfo(it) }
        val byMemory = ((memory.availMem - BYTES_KEPT_FREE) / BYTES_PER_JOB).toInt()
        // More than six at once is no quicker on the Nova.
        return byMemory.coerceIn(1, Runtime.getRuntime().availableProcessors().coerceIn(1, 6))
    }

    /** Unpacks the kit (assets `otherm_kit.zip`) into the work folder. */
    private fun copyKit(ctx: Context, work: File) {
        ZipInputStream(ctx.assets.open("otherm_kit.zip").buffered()).use { zip ->
            while (true) {
                val entry = zip.nextEntry ?: break
                if (entry.isDirectory) continue
                val out = File(work, entry.name)
                if (!out.canonicalPath.startsWith(work.canonicalPath + File.separator)) fail("The app's build files are damaged.")
                out.parentFile?.mkdirs()
                out.outputStream().use { o -> zip.copyTo(o) }
            }
        }
    }

    private fun sizeOf(dir: File): Long = dir.walkTopDown().filter { it.isFile }.sumOf { it.length() }

    /** The two programs shipped with the app's native libraries (the only place an app may run programs from). */
    private class Tools(ctx: Context, private val work: File) {
        private val dir = ctx.applicationInfo.nativeLibraryDir

        fun translator(vararg args: String) = run("translator-${args[0]}", listOf("$dir/libotm_translator.so", *args))
        fun llvm(tool: String, vararg args: String) = run(args.lastOrNull()?.substringAfterLast('/') ?: tool, listOf("$dir/libotm_llvm.so", tool, *args))

        private fun run(name: String, command: List<String>) {
            if (cancelled) fail("The build was stopped.")
            val log = File(work, "tmp/${name.replace(Regex("[^A-Za-z0-9._-]"), "_")}.log")
            val builder = ProcessBuilder(command).directory(work).redirectErrorStream(true).redirectOutput(log)
            builder.environment()["TMPDIR"] = File(work, "tmp").absolutePath
            builder.environment()["HOME"] = work.absolutePath
            val process = builder.start()
            running.add(process)
            val code = try { process.waitFor() } finally { running.remove(process) }
            if (cancelled) fail("The build was stopped.")
            if (code != 0) {
                val tail = runCatching { log.readLines().takeLast(12).joinToString("\n") }.getOrDefault("")
                Log.e(TAG, "${command.joinToString(" ")} failed ($code):\n$tail")
                // Code 137: the system ended it, almost always for memory.
                val why = if (code == 137) "The system stopped it, probably for lack of memory. Close other apps and start the game again." else tail.take(600)
                fail("Building the game failed ($name, code $code).\n$why")
            }
            log.delete()
        }
    }
}
