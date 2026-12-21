package com.noryan.nebulos.core.gba

import android.content.Context
import android.graphics.Bitmap
import android.media.AudioAttributes
import android.media.AudioFormat
import android.media.AudioTrack
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import com.noryan.nebulos.api.Pad
import com.noryan.nebulos.api.menu.CoreSessionBase
import com.noryan.nebulos.shared.EmuSession
import com.noryan.nebulos.shared.GbKey
import java.io.File
import java.nio.ByteBuffer
import java.nio.ByteOrder

/**
 * One running game: mGBA through [GbaNative], shown by the shared EmulatorScreen ([EmuSession]) and driven by Nebulos's menu and controller router ([CoreSessionBase]).
 * Controller: Nebulos A / X = Game Boy A, B / Y = B, L1 / R1 = the Advance's shoulder buttons, the left stick = the D-pad.
 */
class GbaSession(private val activity: android.app.Activity, context: Context, romPath: String, saveDir: File) : CoreSessionBase(context, "gba", romPath), EmuSession {
    private val g: Long = GbaNative.open(romPath, saveDir.absolutePath)
    val opened get() = g != 0L
    override val width = if (opened) GbaNative.width(g) else 240
    override val height = if (opened) GbaNative.height(g) else 160
    override val isGba = opened && GbaNative.isGba(g)

    init { android.util.Log.i("GbaSession", "opened=$opened size=${width}x$height gba=$isGba rom=$romPath") }

    @Volatile var keys = 0
    @Volatile var paused = false
    private val held = HashMap<Int, MutableSet<Pad>>()
    private var closed = false

    private val bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888)
    private val image = bitmap.asImageBitmap()
    private val pixels = ByteBuffer.allocateDirect(width * height * 4).order(ByteOrder.nativeOrder())

    private val pcm = ShortArray(4096 * 2)
    private val track: AudioTrack = AudioTrack.Builder()
        .setAudioAttributes(AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
        .setAudioFormat(AudioFormat.Builder().setEncoding(AudioFormat.ENCODING_PCM_16BIT).setSampleRate(48000).setChannelMask(AudioFormat.CHANNEL_OUT_STEREO).build())
        .setPerformanceMode(AudioTrack.PERFORMANCE_MODE_LOW_LATENCY)
        .setBufferSizeInBytes(48000 / 10 * 4)
        .build().also { runCatching { it.play() } }

    override fun runFrame(keys: Int) {
        if (!opened || closed) return
        GbaNative.runFrame(g, keys)
        val n = GbaNative.audio(g, pcm, 4096)
        if (n > 0) runCatching { track.write(pcm, 0, n * 2, AudioTrack.WRITE_NON_BLOCKING) }
    }

    override fun frame(): ImageBitmap {
        pixels.rewind(); if (opened && !closed) GbaNative.video(g, pixels); pixels.rewind()
        bitmap.copyPixelsFromBuffer(pixels)
        return image
    }

    override fun saveState(): Boolean = opened && GbaNative.saveState(g, File(context.cacheDir, "quick.state").absolutePath)
    override fun loadState(): Boolean = opened && GbaNative.loadState(g, File(context.cacheDir, "quick.state").absolutePath)

    override fun pause() { paused = true; if (!closed) runCatching { track.pause() }; releaseAll() }
    override fun resume() { paused = false; if (!closed) runCatching { track.play() } }

    override fun writeState(slot: Int, file: File): Boolean { file.parentFile?.mkdirs(); return opened && GbaNative.saveState(g, file.absolutePath) }
    override fun readState(slot: Int, file: File): Boolean = opened && GbaNative.loadState(g, file.absolutePath)

    fun releaseAll() { held.clear(); keys = 0 }

    override fun close() {
        if (closed) return
        releaseAll()
        closed = true
        runCatching { track.stop(); track.release() }
        if (opened) GbaNative.close(g)
        // the game screen goes away too, and its process with it (the emulator keeps global state)
        val main = android.os.Handler(android.os.Looper.getMainLooper())
        main.postDelayed({ if (!activity.isFinishing) activity.finishAndRemoveTask() }, 250)
        main.postDelayed({ android.os.Process.killProcess(android.os.Process.myPid()) }, 500)
    }

    override fun injectButton(pad: Pad, pressed: Boolean) {
        val bit = when (pad) {
            Pad.A, Pad.X -> GbKey.A; Pad.B, Pad.Y -> GbKey.B; Pad.START -> GbKey.START; Pad.SELECT -> GbKey.SELECT
            Pad.DPAD_UP -> GbKey.UP; Pad.DPAD_DOWN -> GbKey.DOWN; Pad.DPAD_LEFT -> GbKey.LEFT; Pad.DPAD_RIGHT -> GbKey.RIGHT
            Pad.L1 -> GbKey.L; Pad.R1 -> GbKey.R
            else -> return
        }
        hold(bit, pad, pressed)
    }

    override fun injectAxis(pad: Pad, value: Float) {
        val bit = when (pad) { Pad.LS_UP -> GbKey.UP; Pad.LS_DOWN -> GbKey.DOWN; Pad.LS_LEFT -> GbKey.LEFT; Pad.LS_RIGHT -> GbKey.RIGHT; else -> return }
        hold(bit, pad, value >= 0.5f)
    }

    private fun hold(bit: Int, source: Pad, pressed: Boolean) {
        val s = held.getOrPut(bit) { mutableSetOf() }
        if (pressed) s.add(source) else s.remove(source)
        keys = if (s.isNotEmpty()) keys or bit else keys and bit.inv()
    }
}
