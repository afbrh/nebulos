package com.noryan.nebulos.shared

import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.toComposeImageBitmap
import kotlinx.cinterop.*
import nebulos.gba.*
import org.jetbrains.skia.ColorAlphaType
import org.jetbrains.skia.ColorType
import org.jetbrains.skia.Image
import org.jetbrains.skia.ImageInfo
import platform.AVFAudio.*
import platform.Foundation.*

/** A Game Boy / Color / Advance game running on mGBA (the C core in gbacore/), with sound through AVAudioEngine. */
@OptIn(ExperimentalForeignApi::class)
class IosGbaSession(rom: String, private val saveDir: String) : EmuSession {
    private val g = nb_open(rom, saveDir) ?: error("not a Game Boy game: $rom")
    override val width = nb_width(g)
    override val height = nb_height(g)
    override val isGba = nb_is_gba(g) == 1
    private val statePath = "$saveDir/${rom.substringAfterLast('/').substringBeforeLast('.')}.state"
    private var closed = false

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

    override fun runFrame(keys: Int) {
        if (closed) return
        nb_run_frame(g, keys.toUInt())
        val n = nb_audio(g, pcm, 4096)
        if (n > 0) {
            val buf = AVAudioPCMBuffer(pCMFormat = format, frameCapacity = n.toUInt())
            buf.frameLength = n.toUInt()
            val l = buf.floatChannelData!![0]!!; val r = buf.floatChannelData!![1]!!
            for (i in 0 until n) { l[i] = pcm[i * 2] / 32768f; r[i] = pcm[i * 2 + 1] / 32768f }
            player.scheduleBuffer(buf, completionHandler = null)
        }
    }

    override fun frame(): ImageBitmap {
        val px = nb_video(g)!!
        val bytes = px.reinterpret<ByteVar>().readBytes(width * height * 4)
        return Image.makeRaster(ImageInfo(width, height, ColorType.RGBA_8888, ColorAlphaType.OPAQUE), bytes, width * 4).toComposeImageBitmap()
    }

    override fun saveState() = nb_save_state(g, statePath) == 1
    override fun loadState() = nb_load_state(g, statePath) == 1

    override fun close() {
        if (closed) return
        closed = true
        runCatching { player.stop(); engine.stop() }
        nb_close(g)
        nativeHeap.free(pcm)
    }
}
