package com.noryan.nebulos.data

import android.content.Context
import android.graphics.BitmapFactory
import android.util.LruCache
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import java.io.File

/**
 * Box art for the Box Art view: small JPEGs the Nebulos Mac builder (Accreator) puts on the device, one per game, named after the game's file
 * (`Pokemon Shield.jpg` for `Pokemon Shield.xci`) in `<app files>/boxart`. The art is not part of the app: no art file = the game's name on its tile.
 */
object BoxArt {
    fun dir(ctx: Context): File = File(ctx.getExternalFilesDir(null) ?: ctx.filesDir, "boxart")

    private val cache = object : LruCache<String, ImageBitmap>(24 * 1024 * 1024) {
        override fun sizeOf(key: String, value: ImageBitmap) = value.width * value.height * 4
    }
    private var index: Map<String, File> = emptyMap()
    private var indexStamp = -1L

    private fun norm(s: String) = s.lowercase().replace(Regex("[^a-z0-9]+"), " ").trim()

    /** The art files by exact name and by a loosened name (a game renamed on the Mac still finds its art by title). Re-read when the folder changes. */
    private fun files(ctx: Context): Map<String, File> {
        val d = dir(ctx)
        val stamp = d.lastModified() + (d.list()?.size ?: 0)
        if (stamp != indexStamp) {
            indexStamp = stamp
            cache.evictAll()
            val m = HashMap<String, File>()
            d.listFiles { f -> f.extension.equals("jpg", true) || f.extension.equals("png", true) }?.forEach { m[it.nameWithoutExtension] = it; m["~" + norm(it.nameWithoutExtension)] = it }
            index = m
        }
        return index
    }

    private fun fileFor(ctx: Context, g: GameEntity): File? {
        val m = files(ctx)
        if (m.isEmpty()) return null
        val stem = g.fileName.substringBeforeLast('.')
        return m[stem] ?: m["~" + norm(stem)] ?: m["~" + norm(g.title)]
    }

    /** The decoded cover (about 180 px wide), or null when the game has no art. Cached. */
    fun load(ctx: Context, g: GameEntity): ImageBitmap? {
        val f = fileFor(ctx, g) ?: return null
        cache.get(f.path)?.let { return it }
        val bmp = runCatching { BitmapFactory.decodeFile(f.path) }.getOrNull() ?: return null
        val img = bmp.asImageBitmap()
        cache.put(f.path, img)
        return img
    }

    fun has(ctx: Context): Boolean = files(ctx).isNotEmpty()
}
