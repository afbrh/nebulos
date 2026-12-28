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
        (((fm.contentsOfDirectoryAtPath("$root/games", null) as? List<*>) ?: emptyList<Any>()).mapNotNull { it as? String }
            .filter { !it.startsWith(".") }.sorted()
            .map { f ->
                val title = f.substringBeforeLast('.')
                ShelfGame(title.lowercase().hashCode().toLong() and 0x7fffffffL, title, f, extToSystem(f.substringAfterLast('.', "").lowercase()))
            } + switchGames()).sortedBy { it.title.lowercase() }

    /** The Switch ports: no file in the games folder, their game files live in Documents/Nebulos/data/switch-<key>. A game is listed when its library (a framework in this app) is built in. */
    private val SWITCH = listOf("The Legend of Zelda - Skyward Sword HD" to "sshd", "The Legend of Zelda - Link's Awakening (Switch)" to "las", "The Legend of Zelda - Echoes of Wisdom" to "eow", "The Legend of Zelda - Tears of the Kingdom" to "totk", "The Legend of Zelda - Breath of the Wild" to "botw", "The Legend of Zelda - Twilight Princess" to "tphd", "The Legend of Zelda - The Wind Waker" to "wwhd", "The Legend of Zelda - A Link Between Worlds" to "albw")
    private fun switchGames(): List<ShelfGame> {
        val fw = NSBundle.mainBundle.privateFrameworksPath ?: return emptyList()
        return SWITCH.filter { (_, key) -> val prefix = if (key == "tphd" || key == "wwhd") "WiiU" else if (key == "albw") "N3ds" else "Switch"
            fm.fileExistsAtPath("$fw/$prefix${key.replaceFirstChar { it.uppercase() }}.framework")
        }
            .map { (title, _) -> ShelfGame(title.lowercase().hashCode().toLong() and 0x7fffffffL, title, "$title.switchgame", "SWITCH") }
    }
    /** "sshd", "las" or "eow" for a Switch game's file name, else null. */
    fun switchKey(fileName: String): String? = if (fileName.endsWith(".switchgame")) SWITCH.firstOrNull { fileName.startsWith(it.first) }?.second else null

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
