package com.noryan.nebulos.core.albw

import android.content.Context
import android.util.Log
import com.noryan.nebulos.api.save.SaveRoot
import com.noryan.nebulos.recomp.RecompSaveData
import java.io.File

/**
 * Where the game's program finds things:
 * - the game's library (it holds game code, so it is not in the app): put in `Android/data/<Nebulos>/files/albw/native` from the Mac
 *   (albw-src/nebulos/push.sh) and copied into the app's private storage, where Android lets code be loaded from;
 * - settings and logs of the port: `files/albw/data`; test switches: `Android/data/<Nebulos>/files/albw/albw.env`;
 * - the saves `_Nebulos/albw-core/save`, the port's save states `_Nebulos/albw-core/states`.
 */
object AlbwFiles {
    private const val TAG = "AlbwFiles"
    private val LIBRARY = listOf("libalbw.so", "libalbw.ssmap")

    class Failure(message: String) : Exception(message)

    /** Off the main thread: checks the ROM, copies a new library in, and returns the program's environment. */
    fun prepare(ctx: Context, romPath: String): Map<String, String> {
        val rom = File(romPath)
        if (!rom.isFile || !rom.canRead()) throw Failure("The ROM could not be read.")
        if (AlbwRom.productCode(rom) != AlbwRom.PRODUCT) throw Failure(AlbwRom.REFUSAL)
        val external = File(ctx.getExternalFilesDir(null), "albw").also { it.mkdirs() }
        val root = File(ctx.filesDir, "albw")
        val lib = File(root, "lib").also { it.mkdirs() }
        for (name in LIBRARY) install(File(external, "native/$name"), File(lib, name))
        if (LIBRARY.any { !File(lib, it).isFile }) throw Failure(
            "The game's code is not on this device yet.\n\nIt is built from your own game on the Mac and copied here (albw-src/nebulos/push.sh).")
        val data = File(root, "data").also { it.mkdirs() }
        // the port writes its save states to <data>/share/albw-port/states
        if (RecompSaveData.link(ctx, "albw", File(data, "share/albw-port"), sub = "states", linkName = "states") == null)
            Log.w(TAG, "states link failed: save states stay in ${data.path}/share/albw-port/states")
        return mapOf(
            "ALBW_NB_LIB" to File(lib, "libalbw.so").absolutePath,
            "ALBW_NB_ASSETS" to lib.absolutePath,
            "ALBW_NB_EXT" to external.absolutePath,
            "ALBW_DATA_DIR" to data.absolutePath,
            "ALBW_SAVE_DIR" to SaveRoot.coreSubDir(ctx, "albw", "save").absolutePath,
            "ALBW_ROM" to rom.absolutePath,
        )
    }

    private fun install(from: File, to: File) {
        if (!from.isFile || (to.isFile && to.length() == from.length() && to.lastModified() == from.lastModified())) return
        val part = File(to.path + ".part")
        part.delete()
        from.inputStream().use { i -> part.outputStream().use { o -> i.copyTo(o) } }
        part.setLastModified(from.lastModified())
        part.setReadOnly()
        if (!part.renameTo(to)) throw Failure("The game's code could not be copied in.")
        Log.i(TAG, "installed ${to.name} (${to.length()} bytes)")
    }
}
