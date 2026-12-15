package com.noryan.nebulos.api

import android.hardware.Sensor
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import android.os.Handler
import java.io.File

/**
 * Nothing in Nebulos reacts to the accelerometer. The app's build replaces every `SensorManager.registerListener` call, its own
 * and every engine's and library's, with [registerListener] here (see app/build.gradle.kts), which refuses the sensors that are
 * made from the accelerometer.
 */
object NoAccelerometer {
    private val refused = setOf(
        Sensor.TYPE_ACCELEROMETER, Sensor.TYPE_ACCELEROMETER_UNCALIBRATED, Sensor.TYPE_GRAVITY, Sensor.TYPE_LINEAR_ACCELERATION,
        Sensor.TYPE_ROTATION_VECTOR, Sensor.TYPE_GAME_ROTATION_VECTOR, Sensor.TYPE_GEOMAGNETIC_ROTATION_VECTOR,
    )

    @JvmStatic
    fun registerListener(m: SensorManager, l: SensorEventListener?, s: Sensor?, rate: Int): Boolean =
        s != null && s.type !in refused && m.registerListener(l, s, rate)

    @JvmStatic
    fun registerListener(m: SensorManager, l: SensorEventListener?, s: Sensor?, rate: Int, latencyUs: Int): Boolean =
        s != null && s.type !in refused && m.registerListener(l, s, rate, latencyUs)

    @JvmStatic
    fun registerListener(m: SensorManager, l: SensorEventListener?, s: Sensor?, rate: Int, handler: Handler?): Boolean =
        s != null && s.type !in refused && m.registerListener(l, s, rate, handler)

    @JvmStatic
    fun registerListener(m: SensorManager, l: SensorEventListener?, s: Sensor?, rate: Int, latencyUs: Int, handler: Handler?): Boolean =
        s != null && s.type !in refused && m.registerListener(l, s, rate, latencyUs, handler)

    /** The Switch runtime reads the sensors itself, through SDL: its "Motion controls" setting is written off before every start. */
    fun stillController(dataRoot: File) {
        runCatching {
            dataRoot.mkdirs()
            val ini = File(dataRoot, "smorecompandroid.ini")
            val old = if (ini.isFile) ini.readText() else ""
            val line = "motion = 0"
            val key = Regex("(?m)^motion\\s*=.*$")
            ini.writeText(if (key.containsMatchIn(old)) key.replace(old, line) else "$line\n$old")
        }
    }
}
