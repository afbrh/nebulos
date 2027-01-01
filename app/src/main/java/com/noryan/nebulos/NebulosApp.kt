package com.noryan.nebulos

import android.app.Application
import android.os.Process
import androidx.room.Room
import com.noryan.nebulos.core.watermelonds.NebulosHiltApplication
import com.noryan.nebulos.data.AppDatabase
import com.noryan.nebulos.data.MIGRATION_2_3
import com.noryan.nebulos.data.MIGRATION_3_4
import com.noryan.nebulos.data.Prefs
import dagger.hilt.android.HiltAndroidApp

/**
 * One Application class serves every process of the app (the main shell and the per-core game processes
 * :botw, :ph, ...). Only the main process builds the registry/database; core processes stay light.
 */
@HiltAndroidApp
class NebulosApp : NebulosHiltApplication() {
    lateinit var db: AppDatabase; private set
    lateinit var prefs: Prefs; private set

    override fun onCreate() {
        super.onCreate() // WatermelonDS' Hilt/native init for :melonds must run first
        // every process, so every game: SDL must not turn the accelerometer into a joystick (the Java side is covered by NoAccelerometer)
        runCatching { android.system.Os.setenv("SDL_ACCELEROMETER_AS_JOYSTICK", "0", true) }
        com.noryan.nebulos.api.crash.NebulosCrashGuard.install(this) // core processes: no silent relaunch after a crash
        if (!isMainProcess()) return
        CoreBootstrap.registerAll()
        db = Room.databaseBuilder(this, AppDatabase::class.java, "nebulos.db").addMigrations(MIGRATION_2_3, MIGRATION_3_4)
            // Only the pre-migration v1 schema may still be rebuilt from scratch (the library is re-scanned); 2+ always migrate.
            .fallbackToDestructiveMigrationFrom(true, 1).build()
        prefs = Prefs(this)
        cleanLeftovers()
        runCatching { com.noryan.nebulos.system.SelfUpdate.cleanup(this) }
        writeStorageReport()
        copyEngineLogs()
    }

    /** The Switch engine writes its log (and a crash's trace) into the game's private data, which adb cannot read: a copy goes to files/logs on each app start. */
    fun copyEngineLogs() {
        val out = getExternalFilesDir(null)?.let { java.io.File(it, "logs") } ?: return
        Thread {
            runCatching {
                filesDir.walkTopDown().maxDepth(3).filter { it.isFile && it.name.startsWith("totkrecomp") && it.name.endsWith(".log") }.forEach {
                    it.copyTo(java.io.File(out.apply { mkdirs() }, "${it.relativeTo(filesDir).path.replace('/', '-')}"), overwrite = true)
                }
            }
        }.also { it.isDaemon = true; it.priority = Thread.MIN_PRIORITY }.start()
    }

    /** One-time (marker file) removal of space left behind by removed cores and old builds; adb cannot delete app-owned files, so the app does it. */
    private fun cleanLeftovers() {
        val marker = java.io.File(filesDir, ".cleanup-2026-12-07")
        if (marker.exists()) return
        Thread {
            runCatching {
                val ext = getExternalFilesDir(null)
                listOfNotNull(java.io.File(filesDir, "ssb"), java.io.File(cacheDir, "melee-shaders"), java.io.File(noBackupFilesDir, "wwhd"), ext?.let { java.io.File(it, "wwhd") })
                    .forEach { it.deleteRecursively() }
                // stale copies of the Emerald game library next to the live one (files/emerald/game/libgame.so)
                java.io.File(filesDir, "emerald").listFiles { f -> f.isFile && f.name.startsWith("libgame.so") }?.forEach { it.delete() }
                marker.createNewFile()
            }
        }.also { it.isDaemon = true; it.priority = Thread.MIN_PRIORITY }.start()
    }

    /** Writes storage-report.txt into the app's external folder (adb pull-able): the sizes of the app's private folders, so a space hog can be found without root. */
    private fun writeStorageReport() {
        val out = getExternalFilesDir(null)?.let { java.io.File(it, "storage-report.txt") } ?: return
        Thread {
            runCatching {
                fun size(f: java.io.File): Long = if (f.isFile) f.length() else f.listFiles()?.sumOf { size(it) } ?: 0L
                val sb = StringBuilder()
                fun walk(f: java.io.File, depth: Int, pad: String) {
                    val kids = f.listFiles()?.map { it to size(it) }?.filter { it.second >= 20L shl 20 }?.sortedByDescending { it.second } ?: return
                    for ((k, n) in kids) {
                        sb.append(pad).append("%8.1f MB  ".format(n / 1048576.0)).append(k.name).append(if (k.isDirectory) "/" else "").append('\n')
                        if (k.isDirectory && depth > 1) walk(k, depth - 1, "$pad    ")
                    }
                }
                sb.append("dataDir ").append(dataDir.path).append(": ").append("%.1f MB".format(size(dataDir) / 1048576.0)).append("\n(only entries of 20 MB or more)\n")
                walk(dataDir, 4, "")
                out.writeText(sb.toString())
            }
        }.also { it.isDaemon = true; it.priority = Thread.MIN_PRIORITY }.start()
    }

    private fun isMainProcess(): Boolean =
        Application.getProcessName() == packageName
}
