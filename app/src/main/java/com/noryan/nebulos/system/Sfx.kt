package com.noryan.nebulos.system

import android.content.Context
import android.media.AudioAttributes
import android.media.AudioFormat
import android.media.AudioTrack
import kotlin.math.PI
import kotlin.math.exp
import kotlin.math.sin

/**
 * Console-style menu sounds, made from short synthesized tones (no sound files): a soft tick when the D-pad moves, a brighter two-note
 * blip for A, a lower one for B, and a rising chime at start-up. Plays on the media volume; Settings > MENU SOUNDS turns it off.
 */
object Sfx {
    enum class Kind { MOVE, SELECT, BACK, BOOT }

    private const val RATE = 22050
    private val tracks = HashMap<Kind, AudioTrack>()
    @Volatile var enabled = true

    private fun tone(parts: List<Triple<Double, Double, Double>>, gain: Double): ShortArray {
        // parts = (frequency Hz, start s, length s); each note decays exponentially under a short attack
        val total = parts.maxOf { it.second + it.third }
        val out = DoubleArray((total * RATE).toInt() + 1)
        for ((f, start, len) in parts) {
            val s0 = (start * RATE).toInt()
            for (i in 0 until (len * RATE).toInt()) {
                val t = i.toDouble() / RATE
                val env = minOf(1.0, t / 0.004) * exp(-t * 7.0 / len)
                val k = s0 + i
                if (k < out.size) out[k] += sin(2 * PI * f * t) * env + 0.25 * sin(4 * PI * f * t) * env
            }
        }
        return ShortArray(out.size) { (out[it].coerceIn(-1.0, 1.0) * gain * 32767).toInt().toShort() }
    }

    private fun build(kind: Kind): AudioTrack {
        val pcm = when (kind) {
            Kind.MOVE -> tone(listOf(Triple(1300.0, 0.0, 0.035)), 0.22)
            Kind.SELECT -> tone(listOf(Triple(880.0, 0.0, 0.07), Triple(1320.0, 0.05, 0.11)), 0.3)
            Kind.BACK -> tone(listOf(Triple(660.0, 0.0, 0.06), Triple(440.0, 0.045, 0.1)), 0.3)
            Kind.BOOT -> tone(listOf(Triple(523.25, 0.0, 0.35), Triple(783.99, 0.16, 0.4), Triple(1046.5, 0.32, 0.7)), 0.3)
        }
        val t = AudioTrack.Builder()
            .setAudioAttributes(AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build())
            .setAudioFormat(AudioFormat.Builder().setEncoding(AudioFormat.ENCODING_PCM_16BIT).setSampleRate(RATE).setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build())
            .setBufferSizeInBytes(pcm.size * 2).setTransferMode(AudioTrack.MODE_STATIC).build()
        t.write(pcm, 0, pcm.size)
        return t
    }

    fun load(ctx: Context) {
        enabled = ctx.getSharedPreferences("sfx", Context.MODE_PRIVATE).getBoolean("on", true)
    }

    fun setEnabled(ctx: Context, on: Boolean) {
        enabled = on
        ctx.getSharedPreferences("sfx", Context.MODE_PRIVATE).edit().putBoolean("on", on).apply()
        if (on) play(Kind.SELECT)
    }

    @Synchronized fun play(kind: Kind) {
        if (!enabled) return
        runCatching {
            val t = tracks.getOrPut(kind) { build(kind) }
            t.stop(); t.reloadStaticData(); t.play()
        }
    }
}
