package com.noryan.nebulos.core.mm3d

import android.app.Activity
import android.app.Application
import android.content.ContentProvider
import android.content.ContentValues
import android.database.Cursor
import android.net.Uri
import android.os.Bundle
import android.util.Log
import com.noryan.nebulos.api.save.SaveRoot
import org.citra.citra_emu.CitraApplication
import org.citra.citra_emu.NativeLibrary
import org.citra.citra_emu.activities.EmulationActivity

/** Declared with android:process=":mm3d": runs only in the game process, before Application.onCreate. */
class Mm3dInitProvider : ContentProvider() {
    override fun onCreate(): Boolean {
        val app = context?.applicationContext as? Application ?: return false
        try {
            // Portable save data: sdmc (game saves), nand and save states live in the Nebulos save root.
            val sd = Mm3dCore.saveDirs(app)
            Mm3dCore.migrateOldSaves(sd)
            NativeLibrary.setSaveDirectories(sd.sdmc.absolutePath, sd.nand.absolutePath, sd.states.absolutePath)
            CitraApplication.initializeForEmbedding(app)
        } catch (t: Throwable) {
            Log.e(TAG, "Majora ReMasked embedding init failed", t)
        }
        app.registerActivityLifecycleCallbacks(object : Application.ActivityLifecycleCallbacks {
            override fun onActivityPostCreated(a: Activity, s: Bundle?) { if (a is EmulationActivity) Mm3dHost.attach(a) }
            override fun onActivityPostResumed(a: Activity) { if (a is EmulationActivity) Mm3dHost.resumed(a) }
            override fun onActivityDestroyed(a: Activity) { if (a is EmulationActivity) Mm3dHost.detach(a) }
            override fun onActivityCreated(a: Activity, s: Bundle?) {}
            override fun onActivityStarted(a: Activity) {}
            override fun onActivityResumed(a: Activity) {}
            override fun onActivityPaused(a: Activity) {}
            override fun onActivityStopped(a: Activity) {}
            override fun onActivitySaveInstanceState(a: Activity, o: Bundle) {}
        })
        return true
    }

    override fun query(u: Uri, p: Array<String>?, s: String?, a: Array<String>?, o: String?): Cursor? = null
    override fun getType(uri: Uri): String? = null
    override fun insert(uri: Uri, values: ContentValues?): Uri? = null
    override fun delete(uri: Uri, s: String?, a: Array<String>?): Int = 0
    override fun update(uri: Uri, v: ContentValues?, s: String?, a: Array<String>?): Int = 0

    private companion object { const val TAG = "NebulosMm3d" }
}
