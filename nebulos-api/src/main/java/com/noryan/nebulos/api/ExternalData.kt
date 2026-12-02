package com.noryan.nebulos.api

import android.content.Context
import android.system.Os
import android.util.Log
import java.io.File

/**
 * Game data the Mac builder made, in the app's external folder (`<external files>/native-dumps/<id>`), where the Mac can write and the app
 * can read (the app's private folder is closed to the Mac). A core that reads such data points at it, or, when its engine insists on a file in
 * its own private folder, [link]s the file there: the engine opens it in place and nothing is copied. `.ready`, written last by the
 * Mac, says the folder is complete.
 */
object ExternalData {
    private const val TAG = "ExternalData"

    fun dir(ctx: Context, id: String): File = File(ctx.getExternalFilesDir(null) ?: ctx.filesDir, "native-dumps/$id")

    /** The Mac's finished folder for [id], or null when it is not there (or still being copied). */
    fun ready(ctx: Context, id: String): File? = dir(ctx, id).takeIf { File(it, ".ready").isFile }

    /** The text of a small note the Mac wrote beside the data (a version, for example), or null. */
    fun note(ctx: Context, id: String, name: String): String? = ready(ctx, id)?.let { File(it, name).takeIf { f -> f.isFile }?.readText()?.trim() }

    /**
     * Links each of [names] from the Mac's folder into [dest], unless a file is already there (a real one, or a link that still points at the Mac's).
     * Returns the names that are in place afterwards.
     */
    fun link(ctx: Context, id: String, dest: File, names: List<String>): List<String> {
        val from = ready(ctx, id) ?: return emptyList()
        val done = ArrayList<String>()
        for (name in names) {
            val source = File(from, name)
            if (source.length() == 0L) continue
            val target = File(dest, name)
            try {
                val isLink = runCatching { Os.readlink(target.path) }.getOrNull()
                if (isLink == source.path && target.length() > 0) { done += name; continue }
                if (isLink == null && target.length() > 0) { done += name; continue }    // the device's own file stays
                target.delete()
                dest.mkdirs()
                Os.symlink(source.path, target.path)
                Log.i(TAG, "$id: using $name from the Mac (${source.length()} bytes)")
                done += name
            } catch (t: Throwable) {
                Log.e(TAG, "$id: could not link $name", t)
            }
        }
        return done
    }
}
