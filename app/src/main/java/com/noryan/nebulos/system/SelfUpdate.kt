package com.noryan.nebulos.system

import android.app.PendingIntent
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.pm.PackageInstaller
import android.content.pm.PackageManager
import android.os.Environment
import java.io.File

/**
 * Self-update: Accreator copies a newer Nebulos app file to [FILE] on the device (over the cable or Wi-Fi); Settings then offers the update and
 * [install] puts it in through the system's package installer. As the device owner (kiosk mode) that needs no question and no cable; without it
 * Android asks once. The app restarts itself when the install finishes.
 */
object SelfUpdate {
    val FILE: File get() = File(Environment.getExternalStorageDirectory(), "_nebulos/update/nebulos.apk")

    private fun prefs(ctx: Context) = ctx.getSharedPreferences("selfupdate", Context.MODE_PRIVATE)
    private fun stamp(f: File) = "${f.length()}:${f.lastModified()}"

    data class Pending(val versionName: String, val bytes: Long)

    /** A staged app file for this app that is newer than the one running (higher version, or the same version built later). */
    fun pending(ctx: Context): Pending? = runCatching {
        val f = FILE.takeIf { it.isFile } ?: return null
        val pm = ctx.packageManager
        val staged = pm.getPackageArchiveInfo(f.path, 0) ?: return null
        if (staged.packageName != ctx.packageName) return null
        val cur = pm.getPackageInfo(ctx.packageName, 0)
        // (the device clock can be wrong, so "same version, built later" is judged by remembering which file was installed last)
        val newer = staged.longVersionCode > cur.longVersionCode || (staged.longVersionCode == cur.longVersionCode && stamp(f) != prefs(ctx).getString("installed", null))
        if (newer) Pending(staged.versionName ?: "?", f.length()) else null
    }.getOrNull()

    /** Removes a staged file that has been installed already (called at start). */
    fun cleanup(ctx: Context) {
        if (FILE.isFile && pending(ctx) == null) runCatching { FILE.delete() }
    }

    /** Starts the install; returns an error text, or null when it was handed to the installer. */
    fun install(ctx: Context): String? {
        val f = FILE.takeIf { it.isFile } ?: return "NO UPDATE FILE ON THE DEVICE"
        return runCatching {
            val inst = ctx.packageManager.packageInstaller
            val params = PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL).apply {
                setAppPackageName(ctx.packageName)
                if (android.os.Build.VERSION.SDK_INT >= 31) setRequireUserAction(PackageInstaller.SessionParams.USER_ACTION_NOT_REQUIRED)
            }
            val id = inst.createSession(params)
            inst.openSession(id).use { s ->
                f.inputStream().use { i -> s.openWrite("nebulos.apk", 0, f.length()).use { o -> i.copyTo(o); s.fsync(o) } }
                val pi = PendingIntent.getBroadcast(ctx, id, Intent(ctx, UpdateResultReceiver::class.java).setPackage(ctx.packageName), PendingIntent.FLAG_MUTABLE or PendingIntent.FLAG_UPDATE_CURRENT)
                prefs(ctx).edit().putString("installed", stamp(f)).commit()
                s.commit(pi.intentSender)
            }
            null
        }.getOrElse { "UPDATE FAILED: ${it.message}" }
    }
}

/** Receives the installer's answer: when Android needs a tap (not the device owner), it shows its own question. Success restarts the app by itself. */
class UpdateResultReceiver : BroadcastReceiver() {
    override fun onReceive(ctx: Context, i: Intent) {
        if (i.getIntExtra(PackageInstaller.EXTRA_STATUS, -1) == PackageInstaller.STATUS_PENDING_USER_ACTION) {
            @Suppress("DEPRECATION") val q = i.getParcelableExtra<Intent>(Intent.EXTRA_INTENT)
            q?.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)?.let { runCatching { ctx.startActivity(it) } }
        }
    }
}

/** After an update replaced the app, start it again (the install stops it). */
class UpdatedReceiver : BroadcastReceiver() {
    override fun onReceive(ctx: Context, i: Intent) {
        if (i.action != Intent.ACTION_MY_PACKAGE_REPLACED) return
        SelfUpdate.cleanup(ctx)
        runCatching { ctx.startActivity(Intent(ctx, com.noryan.nebulos.MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) }
    }
}

/** Accreator over the cable: `am broadcast -n .../.system.JoinWifiReceiver --es ssid NAME --es pw PASSWORD`. Only the adb shell may send it (permission DUMP). */
class JoinWifiReceiver : BroadcastReceiver() {
    override fun onReceive(ctx: Context, i: Intent) {
        val ssid = i.getStringExtra("ssid").orEmpty()
        if (i.getBooleanExtra("forget", false)) { WifiControl.forget(ctx, ssid); resultCode = 1; resultData = "OK"; return }
        val err = if (ssid.isEmpty()) "NO NETWORK NAME" else WifiControl.join(ctx, ssid, i.getStringExtra("pw").orEmpty())
        resultCode = if (err == null) 1 else 2
        resultData = err ?: "OK"
    }
}
