package com.noryan.nebulos

import android.app.Application
import android.os.Process
import androidx.room.Room
import com.noryan.nebulos.data.AppDatabase
import com.noryan.nebulos.data.MIGRATION_2_3
import com.noryan.nebulos.data.MIGRATION_3_4
import com.noryan.nebulos.data.Prefs

/**
 * One Application class serves every process of the app (the main shell and the per-core game processes
 * :botw, :ph, ...). Only the main process builds the registry/database; core processes stay light.
 */
class NebulosApp : Application() {
    lateinit var db: AppDatabase; private set
    lateinit var prefs: Prefs; private set

    override fun onCreate() {
        super.onCreate()
        com.noryan.nebulos.api.crash.NebulosCrashGuard.install(this) // core processes: no silent relaunch after a crash
        if (!isMainProcess()) return
        CoreBootstrap.registerAll()
        db = Room.databaseBuilder(this, AppDatabase::class.java, "nebulos.db").addMigrations(MIGRATION_2_3, MIGRATION_3_4)
            // Only the pre-migration v1 schema may still be rebuilt from scratch (the library is re-scanned); 2+ always migrate.
            .fallbackToDestructiveMigrationFrom(true, 1).build()
        prefs = Prefs(this)
    }

    private fun isMainProcess(): Boolean =
        Application.getProcessName() == packageName
}
