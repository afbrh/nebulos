package com.noryan.nebulos.system

import android.content.Context
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.graphics.Color
import java.io.File
import kotlin.math.roundToInt

/**
 * The Retroid Pocket Nova's RGB lights in the sticks. They show the colour of the cover glow, always at 5 % brightness
 * (the colour is scaled so its strongest channel is 5 % of the LED's maximum). Settings > STICK LEDS turns them off.
 * The lights are the two SN3112 LED drivers (left and right stick); where they are missing or not writable nothing happens.
 */
object StickLeds {
    const val BRIGHTNESS = 0.05f
    private val dir = File("/sys/class")

    var enabled by mutableStateOf(true)
        private set

    /** True while the camera is moving between games: the lights dim, then come back up as the new selection grows. */
    var dimmed by mutableStateOf(false)

    fun load(ctx: Context) {
        enabled = ctx.getSharedPreferences("stick_leds", Context.MODE_PRIVATE).getBoolean("on", true)
    }

    fun setEnabled(ctx: Context, on: Boolean) {
        enabled = on
        ctx.getSharedPreferences("stick_leds", Context.MODE_PRIVATE).edit().putBoolean("on", on).apply()
    }

    /** The one colour of a cover glow: its most colourful stop, pushed to full saturation (the cover glow is pastel, which the LEDs show as washed-out white). White when there is none. */
    fun colourOf(glow: List<Color>?): Color {
        val best = glow?.maxByOrNull { c -> maxOf(c.red, c.green, c.blue) - minOf(c.red, c.green, c.blue) } ?: return Color.White
        if (maxOf(best.red, best.green, best.blue) - minOf(best.red, best.green, best.blue) < 0.03f) return Color.White
        val hsv = FloatArray(3)
        android.graphics.Color.colorToHSV(android.graphics.Color.rgb((best.red * 255f).roundToInt(), (best.green * 255f).roundToInt(), (best.blue * 255f).roundToInt()), hsv)
        hsv[1] = 1f; hsv[2] = 1f
        return Color(android.graphics.Color.HSVToColor(hsv))
    }

    /** The text the drivers take for [c] at [level] (0..1) of the 5 % brightness. */
    fun valueOf(c: Color?, level: Float): String {
        val mx = if (c == null) 0f else maxOf(c.red, c.green, c.blue, 0.001f)
        fun level(v: Float) = if (c == null) 0 else (v / mx * 255f * BRIGHTNESS * level).roundToInt()
        return "1-${level(c?.red ?: 0f)}:${level(c?.green ?: 0f)}:${level(c?.blue ?: 0f)}"
    }

    /** Shows [c] at 5 % brightness (times [level]), or switches the lights off (null). */
    fun show(c: Color?, level: Float = 1f) {
        val value = valueOf(c, level)
        for (chip in listOf("sn3112l", "sn3112r")) {      // left and right stick
            write("$chip/led/enable", if (c == null) "0" else "1")
            write("$chip/led/brightness", value)
        }
    }

    private fun write(file: String, v: String) {
        runCatching { File(dir, file).writeText(v) }
    }
}
