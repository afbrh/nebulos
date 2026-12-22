@file:OptIn(kotlinx.cinterop.ExperimentalForeignApi::class)
package com.noryan.nebulos.shared

import androidx.compose.ui.window.ComposeUIViewController
import androidx.compose.runtime.remember
import androidx.compose.runtime.getValue
import androidx.compose.runtime.produceState
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.material3.Text
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import com.noryan.nebulos.ui.Note

/** The iOS app's root view controller: the shared home screen over the games in the app's Documents folder (stand-in games while it is empty). */
fun MainViewController() = ComposeUIViewController {
    val real = IosLibrary.games()
    NebulosApp(games = real.ifEmpty { sampleGames() }, art = IosLibrary.art, version = "iOS 0.1", autoStart = platform.Foundation.NSProcessInfo.processInfo.environment["NEBULOS_AUTOSTART"] as? String,
        gameScreen = { g, _, close ->
            val saves = "${IosLibrary.root}/saves".also { platform.Foundation.NSFileManager.defaultManager.createDirectoryAtPath(it, true, null, null) }
            val rom = "${IosLibrary.root}/games/${g.fileName}"
            val port = IosSnesGames.portFor(g.title)
            val n64 = g.fileName.substringAfterLast('.').lowercase() in listOf("z64", "n64", "v64")
            val shipApi = if (!n64 || g.title.contains("3D", true)) null else if (g.title.contains("Ocarina of Time", true)) OotApi else if (g.title.contains("Majora", true)) MmApi else null
            if (shipApi != null) {
                // an N64 Zelda through its native port (Ship of Harkinian / 2 Ship 2 Harkinian): the first start makes the game files from the ROM
                val home = "${IosLibrary.root}/data/${if (shipApi === OotApi) "shipwright" else "twoship"}"
                val err = remember(g.id) { IosShip.prepare(shipApi, home) }
                if (err == null) ShipScreen(shipApi, rom, home, close) else {
                    Box(Modifier.fillMaxSize().background(Color.Black), contentAlignment = Alignment.Center) { Text(err, color = Color.White, modifier = Modifier.padding(24.dp)) }
                    androidx.compose.runtime.LaunchedEffect(err) { kotlinx.coroutines.delay(4000); close() }
                }
            } else if (g.fileName.endsWith(".nds", true)) {
                // a DS game: the recompiled library for it (personal build) plays the ROM
                val session = remember(g.id) { runCatching { IosDsSession(if (g.title.contains("Spirit Tracks", true)) StApi else PhApi, rom, "$saves/${g.title}.sav", "$saves/${g.title}.state", cornerRight = !g.title.contains("Spirit Tracks", true)) }.getOrNull() }
                if (session != null) EmulatorScreen(session, close, externalKeys = { IosPad.keys() }) else { androidx.compose.runtime.LaunchedEffect(Unit) { close() } }
            } else if (g.fileName.endsWith(".nes", true)) {
                // any NES cartridge: no game data to build, the machine reads the ROM
                val session = remember(g.id) { runCatching { IosSnesSession(NesApi, rom, "$saves/${g.title}.sav", "$saves/${g.title}.state") }.getOrNull() }
                if (session != null) EmulatorScreen(session, close, externalKeys = { IosPad.keys() }) else { androidx.compose.runtime.LaunchedEffect(Unit) { close() } }
            } else if (port != null) {
                // a Super Nintendo game: the first start builds the game data from the ROM (some seconds), then plays
                val session by produceState<Any?>(null, g.id) {
                    value = withContext(Dispatchers.Default) {
                        val err = IosSnesGames.prepare(port, rom, "${IosLibrary.root}/data/$port")
                        if (err != null) err else IosSnesSession(IosSnesGames.api(port)!!, "${IosLibrary.root}/data/$port", "", "$saves/${g.title}.state")
                    }
                }
                when (val s = session) {
                    null -> Box(Modifier.fillMaxSize().background(Color.Black), contentAlignment = Alignment.Center) { Text("GETTING THE GAME READY", color = Color.White) }
                    is String -> { Box(Modifier.fillMaxSize().background(Color.Black), contentAlignment = Alignment.Center) { Text(s, color = Color.White, modifier = Modifier.padding(24.dp)) }
                        androidx.compose.runtime.LaunchedEffect(s) { kotlinx.coroutines.delay(4000); close() } }
                    else -> EmulatorScreen(s as EmuSession, close, externalKeys = { IosPad.keys() })
                }
            } else {
                val session = remember(g.id) { runCatching { IosGbaSession(rom, saves) }.getOrNull() }
                if (session != null) EmulatorScreen(session, close, externalKeys = { IosPad.keys() }) else { androidx.compose.runtime.LaunchedEffect(Unit) { close() } }
            }
        },
        settingsRows = {
        item { Note("Games: Files app > On My iPhone > Nebulos > Nebulos > games. Covers: Nebulos > boxart > square (same file names as on the Nova).") }
        item { Note(if (real.isEmpty()) "No games added yet: showing the timeline's own places." else "${real.size} games found.") }
    })
}
