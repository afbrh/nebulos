package com.noryan.nebulos.shared

import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.toComposeImageBitmap
import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.cinterop.addressOf
import kotlinx.cinterop.usePinned
import org.jetbrains.skia.Image
import platform.Foundation.*
import platform.posix.memcpy

/**
 * The iOS game library: plain files in the app's Documents folder, which the Files app shows (Info.plist: file sharing on).
 *   Documents/Nebulos/games/<Game name>.<ext>           the game files (the Mac builder or the user puts them here)
 *   Documents/Nebulos/boxart/square/<Game name>.jpg      the square covers (same file names as on the Nova)
 *   Documents/Nebulos/boxart/depth_bg/<Game name>.jpg    optional layered cover: the art
 *   Documents/Nebulos/boxart/depth_fg/<Game name>.png    optional layered cover: the logo
 */
@OptIn(ExperimentalForeignApi::class)
object IosLibrary {
    private val fm = NSFileManager.defaultManager

    val root: String by lazy {
        val docs = (NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, true).firstOrNull() as? String) ?: ""
        "$docs/Nebulos".also { r -> listOf("games", "boxart/square", "boxart/depth_bg", "boxart/depth_fg").forEach { fm.createDirectoryAtPath("$r/$it", true, null, null) } }
    }

    /** Every file in the games folder (not hidden ones), as a game. The id comes from the file name, so it stays the same between runs. */
    fun games(): List<ShelfGame> =
        ((fm.contentsOfDirectoryAtPath("$root/games", null) as? List<*>) ?: emptyList<Any>()).mapNotNull { it as? String }
            .filter { !it.startsWith(".") }.sorted()
            .map { f ->
                val title = f.substringBeforeLast('.')
                ShelfGame(title.lowercase().hashCode().toLong() and 0x7fffffffL, title, f, extToSystem(f.substringAfterLast('.', "").lowercase()))
            }

    private fun extToSystem(ext: String) = when (ext) { "gb" -> "GB"; "gbc" -> "GBC"; "gba" -> "GBA"; "nes" -> "NES"; "sfc", "smc" -> "SNES"; "z64", "n64", "v64" -> "N64"; else -> "OTHER" }

    private fun load(path: String): ImageBitmap? {
        val data = NSData.dataWithContentsOfFile(path) ?: return null
        val bytes = ByteArray(data.length.toInt())
        if (bytes.isNotEmpty()) bytes.usePinned { memcpy(it.addressOf(0), data.bytes, data.length) }
        return runCatching { Image.makeFromEncoded(bytes).toComposeImageBitmap() }.getOrNull()
    }

    val art = object : ShelfArt {
        override fun cover(g: ShelfGame): ImageBitmap? = load("$root/boxart/square/${g.title}.jpg")
        override fun depth(g: ShelfGame): Pair<ImageBitmap, ImageBitmap>? {
            val bg = load("$root/boxart/depth_bg/${g.title}.jpg") ?: return null
            val fg = load("$root/boxart/depth_fg/${g.title}.png") ?: return null
            return bg to fg
        }
    }
}
