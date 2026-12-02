// snes_assets zelda3|smw <ROM> <output.dat>: runs the very asset builders the app runs on the device (Zelda3Assets, SmwAssets: Kotlin that uses only java.*).
import java.io.File
import kotlin.system.exitProcess

fun main(args: Array<String>) {
    if (args.size != 3) { System.err.println("usage: snes_assets zelda3|smw <ROM> <output>"); exitProcess(2) }
    val rom = File(args[1]).readBytes()
    try {
        val data = when (args[0]) {
            "zelda3" -> com.noryan.nebulos.core.zelda3.Zelda3Assets.build(rom)
            "smw" -> com.noryan.nebulos.core.smw.SmwAssets.build(rom)
            else -> { System.err.println("unknown game ${args[0]}"); exitProcess(2) }
        }
        File(args[2]).writeBytes(data)
    } catch (e: IllegalArgumentException) {
        System.err.println("error: " + e.message); exitProcess(1)
    }
}
