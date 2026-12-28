package com.noryan.nebulos.api

import android.app.Activity
import android.app.Application
import android.os.Bundle
import android.util.Log
import java.io.File

/**
 * The graphics chip's speed for the running game. The Nova's governor leaves some games at a low clock, where they
 * miss 60 fps; "full speed" holds the top clock while the game is in front. Each game has a recommended value
 * ([recommended]); a different choice made in the menu is remembered for that game.
 */
object GpuSpeed {
    private const val TAG = "NebulosGpu"

    /** Games measured to need full speed, by activity class name. 2026-12-28: Link's Awakening 30 fps -> 60. */
    private val NEEDS_FULL = setOf("LasActivity")

    private val loaded: Boolean by lazy {
        runCatching { java.lang.System.loadLibrary("nebulos_gpu") }.isSuccess && File("/dev/kgsl-3d0").exists()
    }

    private external fun nativeSet(full: Boolean): Boolean

    private fun set(full: Boolean) {
        if (loaded && !runCatching { nativeSet(full) }.getOrDefault(false)) Log.w(TAG, "could not set full speed = $full")
    }

    /** Back to normal speed: the home screen calls this, in case a game ended without pausing. */
    fun release() = set(false)

    class Control internal constructor(private val activity: Activity) {
        val recommended: Boolean = activity.javaClass.simpleName in NEEDS_FULL
        private val file = File(activity.filesDir, "gpu-speed/" +
            (activity.javaClass.name + " " + activity.intent?.getStringExtra("nebulos.title").orEmpty())
                .replace(Regex("[^A-Za-z0-9._-]+"), "_"))
        var full: Boolean = runCatching { file.readText().trim() == "1" }.getOrDefault(recommended)
            private set

        /** The player's choice; the recommended one is "automatic" and is not stored. */
        fun choose(on: Boolean) {
            full = on
            runCatching {
                if (on == recommended) file.delete() else { file.parentFile?.mkdirs(); file.writeText(if (on) "1" else "0") }
            }
            set(on)
        }

        internal fun apply() = set(full)
    }

    /** Applies the game's speed now and on each resume, and releases it on pause. Null where the chip cannot be set. */
    fun attach(activity: Activity): Control? {
        if (!loaded) return null
        val control = Control(activity)
        activity.application.registerActivityLifecycleCallbacks(object : Application.ActivityLifecycleCallbacks {
            override fun onActivityResumed(a: Activity) { if (a === activity) control.apply() }
            override fun onActivityPaused(a: Activity) { if (a === activity) release() }
            override fun onActivityDestroyed(a: Activity) {
                if (a === activity) a.application.unregisterActivityLifecycleCallbacks(this)
            }
            override fun onActivityCreated(a: Activity, b: Bundle?) {}
            override fun onActivityStarted(a: Activity) {}
            override fun onActivityStopped(a: Activity) {}
            override fun onActivitySaveInstanceState(a: Activity, b: Bundle) {}
        })
        control.apply()
        return control
    }
}
