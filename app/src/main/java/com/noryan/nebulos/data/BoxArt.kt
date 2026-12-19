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

    /** One folder of art (the plain covers, or the Square view's redrawn ones in its `square` subfolder), with its own file index and decoded cache. */
    private class Set(val sub: String?) {
        val cache = object : LruCache<String, ImageBitmap>(24 * 1024 * 1024) {
            override fun sizeOf(key: String, value: ImageBitmap) = value.width * value.height * 4
        }
        var index: Map<String, File> = emptyMap()
        var indexStamp = -1L

        fun folder(ctx: Context): File = if (sub == null) dir(ctx) else File(dir(ctx), sub)

        /** The art files by exact name and by a loosened name (a game renamed on the Mac still finds its art by title). Re-read when the folder changes. */
        fun files(ctx: Context): Map<String, File> {
            val d = folder(ctx)
            val stamp = d.lastModified() + (d.list()?.size ?: 0)
            if (stamp != indexStamp) {
                indexStamp = stamp
                cache.evictAll()
                val m = HashMap<String, File>()
                d.listFiles { f -> f.isFile && (f.extension.equals("jpg", true) || f.extension.equals("png", true)) }?.forEach { m[it.nameWithoutExtension] = it; m["~" + norm(it.nameWithoutExtension)] = it }
                index = m
            }
            return index
        }

        fun fileFor(ctx: Context, g: GameEntity): File? {
            val m = files(ctx)
            if (m.isEmpty()) return null
            val stem = g.fileName.substringBeforeLast('.')
            // An N64 game can share its file name with the same game on another system (Ocarina of Time: Switch 2 and N64): its own art is named "<name> (N64)"
            if (g.system == "N64") m["$stem (N64)"]?.let { return it }
            return m[stem] ?: m["~" + norm(stem)] ?: m["~" + norm(g.title)]
        }

        fun load(ctx: Context, g: GameEntity): ImageBitmap? {
            val f = fileFor(ctx, g) ?: return null
            val key = f.path + "@" + f.lastModified()      // a card pushed over the old file is a new key, so it shows without restarting the app
            cache.get(key)?.let { return it }
            val bmp = runCatching { BitmapFactory.decodeFile(f.path) }.getOrNull() ?: return null
            val img = bmp.asImageBitmap()
            cache.put(key, img)
            return img
        }
    }

    private val covers = Set(null)
    private val squares = Set("square")
    private val cleanSquares = Set("square_clean")
    private val depthBack = Set("depth_bg")
    private val depthFront = Set("depth_fg")

    private fun norm(s: String) = s.lowercase().replace(Regex("[^a-z0-9]+"), " ").trim()

    /** The decoded cover (about 180 px wide), or null when the game has no art. Cached. */
    fun load(ctx: Context, g: GameEntity): ImageBitmap? = covers.load(ctx, g)

    /** The game's cover redrawn as a square (the Square view; made by the Mac builder's tools/square_boxart.py), or null when it has none. */
    fun loadSquare(ctx: Context, g: GameEntity): ImageBitmap? = squares.load(ctx, g)

    /** The same squares with the system marking (PlayStation 2 bar, GAME BOY spine, ...) left off (`square_clean`), or null when it has none. */
    fun loadCleanSquare(ctx: Context, g: GameEntity): ImageBitmap? = cleanSquares.load(ctx, g)

    /** The Depth view's two layers (the art alone; the logo with its halo and shadow on transparent), or null when the game has not got both. */
    fun loadDepth(ctx: Context, g: GameEntity): Pair<ImageBitmap, ImageBitmap>? {
        val back = depthBack.load(ctx, g) ?: return null
        val front = depthFront.load(ctx, g) ?: return null
        return back to front
    }

    fun has(ctx: Context): Boolean = covers.files(ctx).isNotEmpty()
}
