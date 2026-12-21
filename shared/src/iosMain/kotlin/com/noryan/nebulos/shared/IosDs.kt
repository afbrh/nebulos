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

/** One of the recompiled DS games behind dscore/nb_ds.h (each game's library has its own prefix). PERSONAL builds: the libraries hold game code. */
interface DsApi {
    fun open(rom: String, save: String): Int
    fun close()
    fun error(): String
    fun fps(): Double
    fun runFrame(keys: UInt, x: Int, y: Int): CPointer<UIntVar>?
    fun audio(out: CPointer<ShortVar>, max: Int): Int
    fun mic(on: Boolean)
    fun stick(x: Int, y: Int)
    fun saveState(path: String): Int
    fun loadState(path: String): Int
}

/** A DS game: both screens stacked, the stylus is a finger on the lower half, sound through AVAudioEngine. */
class IosDsSession(private val api: DsApi, rom: String, save: String, private val statePath: String, override val cornerRight: Boolean = false) : EmuSession {
    init { check(api.open(rom, save) == 0) { api.error() } }
    override val width = 256
    override val height = 384
    override val isGba = false
    override val dual = true
    override val analog = true
    private var sx = 0f
    private var sy = 0f
    override fun stick(x: Float, y: Float) { sx = x; sy = y }
    override val fps get() = api.fps()
    private var closed = false
    private var last: CPointer<UIntVar>? = null
    private var tx = -1
    private var ty = -1

    private val engine = AVAudioEngine()
    private val player = AVAudioPlayerNode()
    private val format = AVAudioFormat(standardFormatWithSampleRate = 48000.0, channels = 2u)
    private val pcm = nativeHeap.allocArray<ShortVar>(4096 * 2)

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

    override fun touch(x: Int, y: Int, down: Boolean) { if (down) { tx = x; ty = y } else { tx = -1; ty = -1 } }
    override fun mic(on: Boolean) = api.mic(on)

    override fun runFrame(keys: Int) {
        if (closed) return
        val (cx, cy) = IosPad.stick()
        val ax = if (cx != 0f || cy != 0f) cx else sx; val ay = if (cx != 0f || cy != 0f) cy else sy
        api.stick((ax * 1000).toInt(), (ay * 1000).toInt())
        last = api.runFrame(keys.toUInt(), tx, ty)    // the shared key bits are the DS's own
        val n = api.audio(pcm, 4096)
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

internal object PhApi : DsApi {
    override fun open(rom: String, save: String) = nebulos.ph.nbph_open(rom, save)
    override fun close() = nebulos.ph.nbph_close()
    override fun error() = nebulos.ph.nbph_error()?.toKString() ?: ""
    override fun fps() = nebulos.ph.nbph_fps()
    override fun runFrame(keys: UInt, x: Int, y: Int) = nebulos.ph.nbph_run_frame(keys, x, y)
    override fun audio(out: CPointer<ShortVar>, max: Int) = nebulos.ph.nbph_audio(out, max)
    override fun mic(on: Boolean) = nebulos.ph.nbph_mic(if (on) 1 else 0)
    override fun stick(x: Int, y: Int) = nebulos.ph.nbph_stick(x, y)
    override fun saveState(path: String) = nebulos.ph.nbph_save_state(path)
    override fun loadState(path: String) = nebulos.ph.nbph_load_state(path)
}

internal object StApi : DsApi {
    override fun open(rom: String, save: String) = nebulos.st.nbst_open(rom, save)
    override fun close() = nebulos.st.nbst_close()
    override fun error() = nebulos.st.nbst_error()?.toKString() ?: ""
    override fun fps() = nebulos.st.nbst_fps()
    override fun runFrame(keys: UInt, x: Int, y: Int) = nebulos.st.nbst_run_frame(keys, x, y)
    override fun audio(out: CPointer<ShortVar>, max: Int) = nebulos.st.nbst_audio(out, max)
    override fun mic(on: Boolean) = nebulos.st.nbst_mic(if (on) 1 else 0)
    override fun stick(x: Int, y: Int) = nebulos.st.nbst_stick(x, y)
    override fun saveState(path: String) = nebulos.st.nbst_save_state(path)
    override fun loadState(path: String) = nebulos.st.nbst_load_state(path)
}
