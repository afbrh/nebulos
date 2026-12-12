package com.noryan.nebulos.system

import android.app.Activity
import android.content.Context
import android.media.AudioManager
import android.provider.Settings

/** The device settings Nebulos controls in kiosk mode (Android's own settings are hidden there): screen brightness, media volume and the 60 / 120 Hz refresh rate. */
object DeviceSettings {
    fun brightness(ctx: Context, pct: Int) {
        runCatching {
            val cr = ctx.contentResolver
            Settings.System.putInt(cr, Settings.System.SCREEN_BRIGHTNESS_MODE, Settings.System.SCREEN_BRIGHTNESS_MODE_MANUAL)
            Settings.System.putInt(cr, Settings.System.SCREEN_BRIGHTNESS, (pct * 255 / 100).coerceAtLeast(8))
        }
    }

    fun volume(ctx: Context, pct: Int) {
        runCatching {
            val am = ctx.getSystemService(Context.AUDIO_SERVICE) as AudioManager
            val max = am.getStreamMaxVolume(AudioManager.STREAM_MUSIC).coerceAtLeast(1)
            am.setStreamVolume(AudioManager.STREAM_MUSIC, (pct * max + 50) / 100, 0)
        }
    }

    /** Pins the screen's floor and ceiling to [hz] system-wide (games included); with an [activity] this screen switches at once too. */
    fun refreshRate(ctx: Context, hz: Int, activity: Activity?) {
        val rate = hz.toFloat()
        val cr = ctx.contentResolver
        // On this Android the two keys live in the secure table (WRITE_SECURE_SETTINGS: adb pm grant, which Accreator does at install); older builds keep them in System.
        runCatching {
            Settings.Secure.putFloat(cr, "min_refresh_rate", rate); Settings.Secure.putFloat(cr, "peak_refresh_rate", rate)
        }.recoverCatching {
            Settings.System.putFloat(cr, "min_refresh_rate", rate); Settings.System.putFloat(cr, "peak_refresh_rate", rate)
        }.onFailure { android.util.Log.w("Nebulos", "refresh rate setting not written: $it") }
        activity?.let { a ->
            val d = a.display ?: return
            val mode = d.supportedModes.firstOrNull { kotlin.math.abs(it.refreshRate - rate) < 1f && it.physicalWidth == d.mode.physicalWidth }
            a.window.attributes = a.window.attributes.also { it.preferredDisplayModeId = mode?.modeId ?: 0; it.preferredRefreshRate = rate }
        }
    }

    /** First launch as the kiosk owner: brightness 50 %, volume muted, refresh rate 120 Hz. Done once; afterwards the user's own choices stand. */
    fun applyDefaultsOnce(activity: Activity) {
        val sp = activity.getSharedPreferences("device_defaults", Context.MODE_PRIVATE)
        if (sp.getBoolean("applied_v1", false) || !Kiosk.isOwner(activity)) return
        brightness(activity, 50); volume(activity, 0); refreshRate(activity, 120, activity)
        sp.edit().putBoolean("applied_v1", true).apply()
    }

    /** The chosen rate: the pinned system-wide ceiling (60 when unset). */
    fun chosenRate(ctx: Context): Int = runCatching { Settings.Secure.getFloat(ctx.contentResolver, "peak_refresh_rate") }.getOrDefault(60f).let { if (it > 90f) 120 else 60 }

    /** Every start: the screen is asked for the chosen rate again (a fresh process otherwise comes up at 60 Hz even with the setting pinned). */
    fun applyChosenRate(activity: Activity) {
        val rate = chosenRate(activity).toFloat()
        val d = activity.display ?: return
        val mode = d.supportedModes.firstOrNull { kotlin.math.abs(it.refreshRate - rate) < 1f && it.physicalWidth == d.mode.physicalWidth }
        activity.window.attributes = activity.window.attributes.also { it.preferredDisplayModeId = mode?.modeId ?: 0; it.preferredRefreshRate = rate }
    }

    /** 120 Hz is the default: once more on devices that were set up before it worked (the first try could not write the setting), then the user's choice stands. */
    fun applyRefreshDefaultOnce(activity: Activity) {
        val sp = activity.getSharedPreferences("device_defaults", Context.MODE_PRIVATE)
        if (sp.getBoolean("hz_v2", false)) return
        refreshRate(activity, 120, activity)
        sp.edit().putBoolean("hz_v2", true).apply()
    }
}
