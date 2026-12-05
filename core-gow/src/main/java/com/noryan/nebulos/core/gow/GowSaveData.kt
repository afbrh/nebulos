package com.noryan.nebulos.core.gow

import android.content.Context
import com.noryan.nebulos.api.save.SaveRoot
import java.io.File

/** Portable save data (nebulos-api/SAVEDATA.md): the memory card images live in `<root>/gow-core/memcards`. */
internal object GowSaveData {
    const val CORE_ID = "gow"
    fun memcardDir(ctx: Context): File = File(SaveRoot.coreDir(ctx, CORE_ID), "memcards").apply { mkdirs() }
}
