package com.noryan.nebulos.api

import android.app.Activity
import android.app.Application
import android.content.Context
import android.os.Build
import android.os.Bundle
import android.util.Log
import java.io.File

/**
 * The Nova's performance mode for the running game: Retroid's own Normal (shown as LOW) / Standard / High, so the clocks are the
 * ones their engineers tested. The game's mode is set while it is in front and the player's own mode comes back
 * when it leaves. Each game has a recommended mode; a different choice made in the menu is remembered for it.
 */
object GpuSpeed {
    private const val TAG = "NebulosGpu"

    /** The values of Retroid's mode property. */
    enum class Mode(val value: String, val label: String) { NORMAL("0", "LOW"), STANDARD("1", "STANDARD"), HIGH("2", "HIGH") }

    /** Games measured to need more than Normal, by activity class name. */
    // None now. Held their own target rate in Normal, 2026-12-28: Skyward Sword (Link's room) 60, Echoes of Wisdom (Suthorn Ruins)
    // 60, Dread (first room) 60, Breath of the Wild (Shrine of Resurrection) 30, Tears (Great Sky Island) 40.
    // Link's Awakening holds its 40 fps lock in Normal since 2027-01-01 (runtime shared-v38, Mabe Village). With 40 FPS off it
    // does not hold 60 there (35-53), so a player who turns the lock off may want Standard.
    private val NEEDS: Map<String, Mode> = emptyMap()

    private val loaded: Boolean by lazy {
        Build.MODEL == "Retroid Pocket Nova" && runCatching { java.lang.System.loadLibrary("nebulos_gpu") }.isSuccess
    }

    private external fun nativeGet(): String
    private external fun nativeSet(mode: String): Boolean

    private fun set(value: String) {
        if (loaded && !runCatching { nativeSet(value) }.getOrDefault(false)) Log.w(TAG, "could not set performance mode $value")
    }

    /** Holds the player's own mode while a game's is in force (the game and the home screen are separate processes). */
    private fun own(context: Context) = File(context.filesDir, "perf-mode/own")

    private fun use(context: Context, mode: Mode) {
        if (!loaded) return
        val own = own(context)
        runCatching { if (!own.exists()) { own.parentFile?.mkdirs(); own.writeText(nativeGet()) } }
        set(mode.value)
    }

    /** Back to the player's own mode: on leaving a game, and from the home screen in case one ended without pausing. */
    fun release(context: Context) {
        val own = own(context)
        if (!loaded || !own.exists()) return
        // Never chosen reads as empty, which the service ignores (the game's minimums would stay): that is Normal.
        set(runCatching { own.readText().trim() }.getOrDefault("").ifEmpty { Mode.NORMAL.value })
        own.delete()
    }

    class Control internal constructor(private val activity: Activity) {
        val recommended: Mode = NEEDS[activity.javaClass.simpleName] ?: Mode.NORMAL
        private val file = File(activity.filesDir, "perf-mode/" +
            (activity.javaClass.name + " " + activity.intent?.getStringExtra("nebulos.title").orEmpty())
                .replace(Regex("[^A-Za-z0-9._-]+"), "_"))
        var mode: Mode = runCatching { Mode.valueOf(file.readText().trim()) }.getOrDefault(recommended)
            private set

        /** The player's choice; the recommended one is "automatic" and is not stored. */
        fun choose(choice: Mode) {
            mode = choice
            runCatching {
                if (choice == recommended) file.delete() else { file.parentFile?.mkdirs(); file.writeText(choice.name) }
            }
            apply()
        }

        internal fun apply() = use(activity, mode)
    }

    /** Applies the game's mode now and on each resume, and releases it on pause. Null on other devices. */
    fun attach(activity: Activity): Control? {
        if (!loaded) return null
        val control = Control(activity)
        activity.application.registerActivityLifecycleCallbacks(object : Application.ActivityLifecycleCallbacks {
            override fun onActivityResumed(a: Activity) { if (a === activity) control.apply() }
            override fun onActivityPaused(a: Activity) { if (a === activity) release(a) }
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
