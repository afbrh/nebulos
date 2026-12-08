package com.noryan.nebulos.system

import android.Manifest
import android.app.Activity
import android.app.ActivityManager
import android.app.admin.DevicePolicyManager
import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.os.Build

/**
 * Kiosk mode: Nebulos as the device's only screen. It works when Nebulos is the device owner, which a computer sets up once with
 * `adb shell dpm set-device-owner com.noryan.nebulos/.system.NebulosAdminReceiver` (needs a device with no accounts; Accreator does this at install).
 * As the device owner Nebulos can lock the screen to itself (lock-task mode: no status bar, no navigation bar, no recents, no other launcher),
 * grant itself the Wi-Fi / Bluetooth permissions and manage Wi-Fi networks. Without it, everything here does nothing and the app behaves as before.
 * [exit] gives the device owner up again.
 */
object Kiosk {
    private fun dpm(ctx: Context) = ctx.getSystemService(DevicePolicyManager::class.java)
    private fun admin(ctx: Context) = ComponentName(ctx, NebulosAdminReceiver::class.java)

    fun isOwner(ctx: Context): Boolean = runCatching { dpm(ctx).isDeviceOwnerApp(ctx.packageName) }.getOrDefault(false)

    fun inLockTask(ctx: Context): Boolean = runCatching {
        ctx.getSystemService(ActivityManager::class.java).lockTaskModeState != ActivityManager.LOCK_TASK_MODE_NONE
    }.getOrDefault(false)

    /** The permissions Nebulos grants itself as the owner (Wi-Fi scan results need location; Android 13 has its own Wi-Fi permission; Bluetooth needs scan and connect). */
    private val GRANTS = listOf(
        Manifest.permission.ACCESS_FINE_LOCATION, Manifest.permission.ACCESS_COARSE_LOCATION,
        "android.permission.NEARBY_WIFI_DEVICES", "android.permission.BLUETOOTH_SCAN", "android.permission.BLUETOOTH_CONNECT",
    )

    /**
     * Idempotent; run every time the main screen starts. As the device owner: lock the task to Nebulos (plus the Settings package, so the Bluetooth
     * pairing and "turn on" questions can show), keep the power-button menu, grant the permissions, switch location on (Wi-Fi scans need it) and make Nebulos
     * the home screen for good. Not the owner: nothing happens.
     */
    fun apply(act: Activity) {
        if (!isOwner(act)) return
        val d = dpm(act); val a = admin(act); val pkg = act.packageName
        runCatching { d.setLockTaskPackages(a, arrayOf(pkg, "com.android.settings")) }
        runCatching { d.setLockTaskFeatures(a, DevicePolicyManager.LOCK_TASK_FEATURE_GLOBAL_ACTIONS) }      // (no status bar, home, recents, notifications, keyguard)
        GRANTS.forEach { p -> runCatching { d.setPermissionGrantState(a, pkg, p, DevicePolicyManager.PERMISSION_GRANT_STATE_GRANTED) } }
        runCatching { d.setLocationEnabled(a, true) }
        runCatching {
            val home = IntentFilter(Intent.ACTION_MAIN).apply { addCategory(Intent.CATEGORY_HOME); addCategory(Intent.CATEGORY_DEFAULT) }
            d.addPersistentPreferredActivity(a, home, ComponentName(act, "com.noryan.nebulos.MainActivity"))
        }
        if (!inLockTask(act)) runCatching { act.startLockTask() }
    }

    /** Gives kiosk mode up: the screen is no longer locked, the home setting is cleared and Nebulos stops being the device owner. */
    fun exit(act: Activity) {
        if (!isOwner(act)) return
        val d = dpm(act); val a = admin(act)
        runCatching { act.stopLockTask() }
        runCatching { d.clearPackagePersistentPreferredActivities(a, act.packageName) }
        runCatching { d.setLockTaskPackages(a, emptyArray()) }
        runCatching { d.clearDeviceOwnerApp(act.packageName) }
    }

    val SETUP_COMMAND = "adb shell dpm set-device-owner com.noryan.nebulos/.system.NebulosAdminReceiver"
}
