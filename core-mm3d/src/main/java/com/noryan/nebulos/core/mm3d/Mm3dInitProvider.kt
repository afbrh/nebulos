package com.noryan.nebulos.core.mm3d

import android.app.Application
import android.content.ContentProvider
import android.content.ContentValues
import android.database.Cursor
import android.net.Uri
import android.util.Log
import org.citra.citra_emu.CitraApplication

/** Declared with android:process=":mm3d": runs only in the game process, before Application.onCreate. */
class Mm3dInitProvider : ContentProvider() {
    override fun onCreate(): Boolean {
        val app = context?.applicationContext as? Application ?: return false
        try {
            CitraApplication.initializeForEmbedding(app)
        } catch (t: Throwable) {
            Log.e(TAG, "Majora ReMasked embedding init failed", t)
        }
        return true
    }

    override fun query(u: Uri, p: Array<String>?, s: String?, a: Array<String>?, o: String?): Cursor? = null
    override fun getType(uri: Uri): String? = null
    override fun insert(uri: Uri, values: ContentValues?): Uri? = null
    override fun delete(uri: Uri, s: String?, a: Array<String>?): Int = 0
    override fun update(uri: Uri, v: ContentValues?, s: String?, a: Array<String>?): Int = 0

    private companion object { const val TAG = "NebulosMm3d" }
}
