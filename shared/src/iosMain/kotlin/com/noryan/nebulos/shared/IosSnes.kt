@file:OptIn(kotlinx.cinterop.ExperimentalForeignApi::class)
package com.noryan.nebulos.shared

import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.toComposeImageBitmap
import kotlinx.cinterop.*
import org.jetbrains.skia.ColorAlphaType
import org.jetbrains.skia.ColorType
import org.jetbrains.skia.Image
import org.jetbrains.skia.ImageInfo
import platform.AVFAudio.*
import platform.Foundation.*
import platform.posix.memcpy
import com.noryan.nebulos.shared.snes.hex

/** One of the snesrev ports behind the shared C interface (snescore/nb_snes.h). Each game's library has its own function prefix. */
interface SnesApi {
    fun open(path: String, save: String): Int
    fun fps(): Double = 60.0
    /** Maps the shared screen's key bits to this core's pad. */
    fun pad(k: Int): UInt
    fun width(): Int
    fun height(): Int
    fun close()
    fun error(): String
    fun runFrame(keys: UInt): CPointer<UIntVar>?
    fun audio(out: CPointer<ShortVar>, max: Int): Int
    fun saveState(path: String): Int
    fun loadState(path: String): Int
    fun flushSave()
}

internal fun readFile(path: String): ByteArray? {
    val data = NSData.dataWithContentsOfFile(path) ?: return null
    val bytes = ByteArray(data.length.toInt())
    if (bytes.isNotEmpty()) bytes.usePinned { memcpy(it.addressOf(0), data.bytes, data.length) }
    return bytes
}

internal fun writeFile(path: String, bytes: ByteArray): Boolean {
    val data = if (bytes.isEmpty()) NSData() else bytes.usePinned { NSData.dataWithBytes(it.addressOf(0), bytes.size.toULong()) }
    return data.writeToFile(path, true)
}

/** A Super Nintendo game on one of the snesrev ports: no emulator, the game's own logic in C. Sound through AVAudioEngine. */
class IosSnesSession(private val api: SnesApi, path: String, save: String, private val statePath: String) : EmuSession {
    init { check(api.open(path, save) == 0) { api.error() } }
    override val width get() = api.width()
    override val height get() = api.height()
    override val isGba = false
    override val console = true
    override val fps get() = api.fps()
    override val bigPad = api.fps() > 0 && api !is NesApi
    private var closed = false
    private var last: CPointer<UIntVar>? = null

    private val engine = AVAudioEngine()
    private val player = AVAudioPlayerNode()
    private val format = AVAudioFormat(standardFormatWithSampleRate = 48000.0, channels = 2u)
    private val pcm = nativeHeap.allocArray<ShortVar>(2048 * 2)

    init {
        runCatching {
            AVAudioSession.sharedInstance().setCategory(AVAudioSessionCategoryPlayback, error = null)
            AVAudioSession.sharedInstance().setActive(true, error = null)
            engine.attachNode(player)
            engine.connect(player, engine.mainMixerNode, format)
            engine.startAndReturnError(null)
            player.play()
        }
    }

    override fun runFrame(keys: Int) {
        if (closed) return
        last = api.runFrame(api.pad(keys))
        val n = api.audio(pcm, 2048)
        if (n > 0) {
            val buf = AVAudioPCMBuffer(pCMFormat = format, frameCapacity = n.toUInt())
            buf.frameLength = n.toUInt()
            val l = buf.floatChannelData!![0]!!; val r = buf.floatChannelData!![1]!!
            for (i in 0 until n) { l[i] = pcm[i * 2] / 32768f; r[i] = pcm[i * 2 + 1] / 32768f }
            player.scheduleBuffer(buf, completionHandler = null)
        }
    }

    override fun frame(): ImageBitmap {
        val bytes = last!!.reinterpret<ByteVar>().readBytes(width * height * 4)
        return Image.makeRaster(ImageInfo(width, height, ColorType.BGRA_8888, ColorAlphaType.OPAQUE), bytes, width * 4).toComposeImageBitmap()
    }

    override fun saveState() = api.saveState(statePath) == 0
    override fun loadState() = api.loadState(statePath) == 0

    override fun close() {
        if (closed) return
        closed = true
        runCatching { player.stop(); engine.stop() }
        api.close()
        nativeHeap.free(pcm)
    }
}

/** Where a game's data lives and how to make it from the player's ROM. */
object IosSnesGames {
    /** The port for [title] (by file name), or null when it is not a game of the snesrev family we have. */
    fun portFor(title: String): String? = when {
        title.contains("Link to the Past", true) -> "zelda3"
        title.contains("Super Mario World", true) -> "smw"
        title.contains("Super Metroid", true) -> "sm"
        else -> null
    }

    private const val BUILDER_VERSION = "1"
    private const val ZELDA3_INI = "[General]\nExtendedAspectRatio = 4:3\n[Graphics]\nNewRenderer = 1\nNoSpriteLimits = 1\nEnhancedMode7 = 0\n[Sound]\nEnableAudio = 1\n"

    /** Makes the game's folder (settings, game data from the ROM). Returns an error text, or null when ready. Slow the first time. */
    fun prepare(port: String, rom: String, dir: String): String? {
        val fm = NSFileManager.defaultManager
        fm.createDirectoryAtPath(dir, true, null, null)
        return when (port) {
            "zelda3" -> {
                if (!fm.fileExistsAtPath("$dir/zelda3.ini")) writeFile("$dir/zelda3.ini", ZELDA3_INI.encodeToByteArray())
                val stamp = readFile("$dir/.assets-version")?.decodeToString()
                if (fm.fileExistsAtPath("$dir/zelda3_assets.dat") && stamp == BUILDER_VERSION) return null
                val bytes = readFile(rom) ?: return "The ROM was not found."
                try {
                    val dat = com.noryan.nebulos.core.zelda3.Zelda3Assets.build(bytes)
                    if (!writeFile("$dir/zelda3_assets.dat", dat)) return "Could not write the game data."
                    writeFile("$dir/.assets-version", BUILDER_VERSION.encodeToByteArray())
                    null
                } catch (e: IllegalArgumentException) { e.message ?: "This ROM is not supported." }
            }
            "smw" -> {
                val stamp = readFile("$dir/.assets-version")?.decodeToString()
                if (fm.fileExistsAtPath("$dir/smw_assets.dat") && stamp == BUILDER_VERSION) return null
                val bytes = readFile(rom) ?: return "The ROM was not found."
                try {
                    val dat = com.noryan.nebulos.core.smw.SmwAssets.build(bytes)
                    if (!writeFile("$dir/smw_assets.dat", dat)) return "Could not write the game data."
                    writeFile("$dir/.assets-version", BUILDER_VERSION.encodeToByteArray())
                    null
                } catch (e: IllegalArgumentException) { e.message ?: "This ROM is not supported." }
            }
            "sm" -> {
                if (fm.fileExistsAtPath("$dir/sm.smc") && readFile("$dir/sm.smc")?.size == 3 shl 20) return null
                val bytes = readFile(rom) ?: return "The ROM was not found."
                val from = when (bytes.size) { 3 shl 20 -> 0; (3 shl 20) + 512 -> 512; else -> return "This file is not the right size. Choose an unmodified Super Metroid (Japan/USA) ROM (3 MB)." }
                val image = bytes.copyOfRange(from, bytes.size)
                if (com.noryan.nebulos.shared.snes.sha1(image).hex() != "da957f0d63d14cb441d215462904c4fa8519c613")
                    return "This ROM is not supported. Choose an unmodified Super Metroid (Japan/USA) ROM."
                if (!writeFile("$dir/sm.smc", image)) "Could not write the game data." else null
            }
            else -> "No port for this game yet."
        }
    }

    fun api(port: String): SnesApi? = when (port) {
        "zelda3" -> Zelda3Api
        "smw" -> SmwApi
        "sm" -> SmApi
        else -> null
    }
}

private object Zelda3Api : SnesApi {
    override fun open(path: String, save: String) = nebulos.zelda3.nbz3_open(path)
    override fun pad(k: Int): UInt {
        fun b(key: Int, bit: Int) = if (k and key != 0) 1u shl bit else 0u
        return b(GbKey.B, 0) or b(GbKey.Y, 1) or b(GbKey.SELECT, 2) or b(GbKey.START, 3) or b(GbKey.UP, 4) or b(GbKey.DOWN, 5) or
            b(GbKey.LEFT, 6) or b(GbKey.RIGHT, 7) or b(GbKey.A, 8) or b(GbKey.X, 9) or b(GbKey.L, 10) or b(GbKey.R, 11)
    }
    override fun width() = nebulos.zelda3.nbz3_width()
    override fun height() = nebulos.zelda3.nbz3_height()
    override fun close() = nebulos.zelda3.nbz3_close()
    override fun error() = nebulos.zelda3.nbz3_error()?.toKString() ?: ""
    override fun runFrame(keys: UInt) = nebulos.zelda3.nbz3_run_frame(keys)?.let { it }
    override fun audio(out: CPointer<ShortVar>, max: Int) = nebulos.zelda3.nbz3_audio(out, max)
    override fun saveState(path: String) = nebulos.zelda3.nbz3_save_state(path)
    override fun loadState(path: String) = nebulos.zelda3.nbz3_load_state(path)
    override fun flushSave() = nebulos.zelda3.nbz3_flush_save()
}

private object SmwApi : SnesApi {
    override fun open(path: String, save: String) = nebulos.smw.nbsmw_open(path)
    override fun pad(k: Int): UInt {
        fun b(key: Int, bit: Int) = if (k and key != 0) 1u shl bit else 0u
        return b(GbKey.B, 0) or b(GbKey.Y, 1) or b(GbKey.SELECT, 2) or b(GbKey.START, 3) or b(GbKey.UP, 4) or b(GbKey.DOWN, 5) or
            b(GbKey.LEFT, 6) or b(GbKey.RIGHT, 7) or b(GbKey.A, 8) or b(GbKey.X, 9) or b(GbKey.L, 10) or b(GbKey.R, 11)
    }
    override fun width() = nebulos.smw.nbsmw_width()
    override fun height() = nebulos.smw.nbsmw_height()
    override fun close() = nebulos.smw.nbsmw_close()
    override fun error() = nebulos.smw.nbsmw_error()?.toKString() ?: ""
    override fun runFrame(keys: UInt) = nebulos.smw.nbsmw_run_frame(keys)
    override fun audio(out: CPointer<ShortVar>, max: Int) = nebulos.smw.nbsmw_audio(out, max)
    override fun saveState(path: String) = nebulos.smw.nbsmw_save_state(path)
    override fun loadState(path: String) = nebulos.smw.nbsmw_load_state(path)
    override fun flushSave() = nebulos.smw.nbsmw_flush_save()
}

private object SmApi : SnesApi {
    override fun open(path: String, save: String) = nebulos.sm.nbsm_open(path)
    override fun pad(k: Int): UInt {
        fun b(key: Int, bit: Int) = if (k and key != 0) 1u shl bit else 0u
        return b(GbKey.B, 0) or b(GbKey.Y, 1) or b(GbKey.SELECT, 2) or b(GbKey.START, 3) or b(GbKey.UP, 4) or b(GbKey.DOWN, 5) or
            b(GbKey.LEFT, 6) or b(GbKey.RIGHT, 7) or b(GbKey.A, 8) or b(GbKey.X, 9) or b(GbKey.L, 10) or b(GbKey.R, 11)
    }
    override fun width() = nebulos.sm.nbsm_width()
    override fun height() = nebulos.sm.nbsm_height()
    override fun close() = nebulos.sm.nbsm_close()
    override fun error() = nebulos.sm.nbsm_error()?.toKString() ?: ""
    override fun runFrame(keys: UInt) = nebulos.sm.nbsm_run_frame(keys)
    override fun audio(out: CPointer<ShortVar>, max: Int) = nebulos.sm.nbsm_audio(out, max)
    override fun saveState(path: String) = nebulos.sm.nbsm_save_state(path)
    override fun loadState(path: String) = nebulos.sm.nbsm_load_state(path)
    override fun flushSave() = nebulos.sm.nbsm_flush_save()
}

/** Any NES cartridge on NESRecomp's cycle-accurate machine (interpreter only: no game code, the ROM is read at run time). */
internal object NesApi : SnesApi {
    override fun open(path: String, save: String) = nebulos.nes.nbn_open(path, save)
    override fun width() = nebulos.nes.nbn_width()
    override fun height() = nebulos.nes.nbn_height()
    override fun fps() = nebulos.nes.nbn_fps()
    override fun close() = nebulos.nes.nbn_close()
    override fun error() = nebulos.nes.nbn_error()?.toKString() ?: ""
    override fun runFrame(keys: UInt) = nebulos.nes.nbn_run_frame(keys)
    override fun audio(out: CPointer<ShortVar>, max: Int) = nebulos.nes.nbn_audio(out, max)
    override fun saveState(path: String) = nebulos.nes.nbn_save_state(path)
    override fun loadState(path: String) = nebulos.nes.nbn_load_state(path)
    override fun flushSave() = nebulos.nes.nbn_flush_save()
    /** The cycle-accurate machine takes the pad as the console shifts it out: A B Select Start Up Down Left Right, most significant bit first (A=0x80 ... Right=0x01). */
    override fun pad(k: Int): UInt {
        fun b(key: Int, bit: Int) = if (k and key != 0) 1u shl bit else 0u
        return b(GbKey.A, 7) or b(GbKey.B, 6) or b(GbKey.SELECT, 5) or b(GbKey.START, 4) or b(GbKey.UP, 3) or b(GbKey.DOWN, 2) or b(GbKey.LEFT, 1) or b(GbKey.RIGHT, 0)
    }
}
