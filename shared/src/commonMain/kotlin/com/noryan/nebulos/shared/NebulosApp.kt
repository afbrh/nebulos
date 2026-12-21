package com.noryan.nebulos.shared

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.layout.LayoutCoordinates
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.ui.Alignment
import androidx.compose.ui.draw.clip
import androidx.compose.ui.input.key.*
import androidx.compose.ui.unit.dp
import com.noryan.nebulos.ui.CoverButtons
import com.noryan.nebulos.ui.SettingsFrame
import com.noryan.nebulos.ui.SegmentedRow
import com.noryan.nebulos.ui.Note
import com.noryan.nebulos.ui.components.FocusLine
import com.noryan.nebulos.ui.theme.NebulosTheme

/**
 * The home screen both apps share: the timeline view and the START / RESUME buttons over an opened game.
 * [games] and [art] come from the platform (Android: its game database and box-art folders; iOS: the app's Documents folder).
 * [canResume] tells whether a game has a save state; [onLaunch] starts it (`resume` = continue from the state).
 */
@Composable
fun NebulosApp(
    games: List<ShelfGame> = sampleGames(), art: ShelfArt = NoShelfArt,
    canResume: (ShelfGame) -> Boolean = { false }, onLaunch: (ShelfGame, Boolean) -> Unit = { _, _ -> },
    version: String = "0.1", gameScreen: (@Composable (ShelfGame, Boolean, () -> Unit) -> Unit)? = null, autoStart: String? = null, settingsRows: androidx.compose.foundation.lazy.LazyListScope.() -> Unit = {},
) {
    NebulosTheme {
        Box(Modifier.fillMaxSize().background(Color.Black)) {
            val specs = remember(games) { TIMELINE_SPECS.filter { sp -> games.any { sp.owns(it.title) } }.ifEmpty { listOf(ZELDA_TIMELINE) } }
            val focus = remember { HashMap<Long, FocusRequester>() }
            val tileCoords = remember { HashMap<Long, LayoutCoordinates>() }
            var launchFor by remember { mutableStateOf<Long?>(null) }
            var resume by remember { mutableStateOf(false) }
            val launchFocus = remember { FocusRequester() }
            var last by remember { mutableStateOf<Long?>(null) }
            var settingsOpen by remember { mutableStateOf(false) }
            var running by remember { mutableStateOf<Pair<ShelfGame, Boolean>?>(null) }
            Box(Modifier.fillMaxSize().onPreviewKeyEvent { e -> if (e.key == Key.ButtonStart && !settingsOpen) { if (e.type == KeyEventType.KeyUp) settingsOpen = true; true } else false }) {
            CompositionLocalProvider(LocalTileCoords provides tileCoords, LocalDepthIdleOnly provides true) {
                TimelineView(specs, games, 0, art, focus, onFocused = { last = it.id }, onOpen = { g ->
                    last = g.id
                    if (launchFor == g.id) launchFor = null else { resume = canResume(g); launchFor = g.id }
                })
            }
            }
            LaunchedEffect(launchFor) { if (launchFor == null) last?.let { id -> kotlinx.coroutines.delay(60); runCatching { focus[id]?.requestFocus() } } }
            val g = games.firstOrNull { it.id == launchFor }
            if (g != null) CoverButtons(g.id, tileCoords, resume, launchFocus, onClose = { launchFor = null },
                onResume = { launchFor = null; onLaunch(g, true); if (gameScreen != null) running = g to true }, onStart = { launchFor = null; onLaunch(g, false); if (gameScreen != null) running = g to false })
            if (!settingsOpen && g == null) Text("SETTINGS", Modifier.align(Alignment.TopEnd).windowInsetsPadding(WindowInsets.safeDrawing).padding(12.dp)
                .clip(RoundedCornerShape(8.dp)).clickable { settingsOpen = true }.padding(horizontal = 12.dp, vertical = 6.dp),
                style = MaterialTheme.typography.labelSmall, color = Color(0xFF8A8A93))
            // testing aid: the platform may name a game to start at once
            LaunchedEffect(autoStart) { if (autoStart != null) games.firstOrNull { it.title == autoStart }?.let { running = it to false } }
            running?.let { (rg, rs) -> if (gameScreen != null) key(rg.id) { gameScreen(rg, rs) { running = null } } }
            if (settingsOpen) SettingsScreen(version, onClose = { settingsOpen = false }, settingsRows)
        }
    }
}

/** One stand-in game for every place on the Zelda, Metroid and Jak timelines, titled from the place's own key. */
fun sampleGames(): List<ShelfGame> {
    var id = 1L
    return TIMELINE_SPECS.flatMap { sp -> sp.nodes.flatMap { n -> n.keys.map { k ->
        val raw = k.substringAfterLast(':').removePrefix("=")
        val title = (if (sp === ZELDA_TIMELINE && !raw.startsWith("the legend of zelda")) "the legend of zelda - $raw" else raw)
        ShelfGame(id++, title.split(' ').joinToString(" ") { w -> w.replaceFirstChar { it.uppercase() } }, "$raw.rom", "SAMPLE")
    } } }.distinctBy { it.title }
}

/** The Settings screen: the shared frame (rows, version at the bottom, the D-pad loop) over the star sky, with the rows the platform adds. B / Back closes it. */
@Composable
fun SettingsScreen(version: String, onClose: () -> Unit, platformRows: androidx.compose.foundation.lazy.LazyListScope.() -> Unit) {
    val versionFocus = remember { FocusRequester() }
    Box(Modifier.fillMaxSize().background(Color.Black).onPreviewKeyEvent { e -> if (e.key == Key.ButtonB || e.key == Key.Back) { if (e.type == KeyEventType.KeyUp) onClose(); true } else false }) {
        SpaceBackdrop(starScroll, 64.dp)
        Box(Modifier.fillMaxSize().windowInsetsPadding(WindowInsets.safeDrawing)) {
            SettingsFrame(version, { Box(Modifier.size(64.dp)) }, versionFocus, onVersion = {}) { firstRow ->
                item { Box(firstRow) { FocusLine("CLOSE SETTINGS") { onClose() } } }
                platformRows()
            }
        }
    }
}
