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
import com.noryan.nebulos.api.ui.CoverGlow
import com.noryan.nebulos.ui.ButtonRow
import com.noryan.nebulos.ui.CoverButtons
import com.noryan.nebulos.ui.SettingsFrame
import com.noryan.nebulos.ui.SegmentedRow
import com.noryan.nebulos.ui.Note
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
    version: String = "0.1", /** The iPhone's plain grid of covers instead of the timeline. */ grid: Boolean = false, /** An iPhone: Settings behind the caret at the top, whichever home screen shows. */ phone: Boolean = grid, /** A controller's held [GbKey] bits, where it does not arrive as key events (the iPhone). */ menuKeys: (() -> Int)? = null, gameScreen: (@Composable (ShelfGame, Boolean, () -> Unit) -> Unit)? = null, autoStart: String? = null, /** The timeline is played by finger (no controller). */ touch: Boolean = false, settingsRows: androidx.compose.foundation.lazy.LazyListScope.() -> Unit = {},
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
            // coverglow: every selection glows in the edge colours of the last selected game's cover (as on the Nova)
            LaunchedEffect(last, art) { games.firstOrNull { it.id == last }?.let { g -> CoverGlow.update(edgeColors(art.cover(g))) } }
            val statusBar = LocalStatusBar.current
            LaunchedEffect(settingsOpen) { statusBar(settingsOpen) }     // (the iPhone shows its status bar while Settings is open)
            // The controller drives the menus, never while a game is running. B, X and START open Settings, as on the Nova.
            if (menuKeys != null) LaunchedEffect(running == null) { if (running == null) MenuPad.poll(menuKeys) }
            MenuPad.Handler { b -> if (!phone && (b == MenuButton.START || b == MenuButton.B || b == MenuButton.X)) { settingsOpen = true; true } else false }
            Box(Modifier.fillMaxSize().onPreviewKeyEvent { e -> if (e.key == Key.ButtonStart && !settingsOpen && !phone) { if (e.type == KeyEventType.KeyUp) settingsOpen = true; true } else false }) {
            CompositionLocalProvider(LocalTileCoords provides tileCoords, LocalDepthIdleOnly provides true) {
                if (grid) GameGrid(games, art, launchFor, onOpen = { g ->
                    last = g.id
                    if (launchFor == g.id) launchFor = null else { resume = canResume(g); launchFor = g.id }
                }) else TimelineView(specs, games, 0, art, focus, onFocused = { last = it.id }, onOpen = { g ->
                    last = g.id
                    if (launchFor == g.id) launchFor = null else { resume = canResume(g); launchFor = g.id }
                }, touch = touch)
            }
            }
            LaunchedEffect(launchFor) { if (launchFor == null) last?.let { id -> kotlinx.coroutines.delay(60); runCatching { focus[id]?.requestFocus() } } }
            val g = games.firstOrNull { it.id == launchFor }
            if (g != null) CoverButtons(g.id, tileCoords, resume, launchFocus, onClose = { launchFor = null },
                onResume = { launchFor = null; onLaunch(g, true); if (gameScreen != null) running = g to true }, onStart = { launchFor = null; onLaunch(g, false); if (gameScreen != null) running = g to false })
            // the SETTINGS label (the iPhone home screen has no settings)
            if (!phone && !settingsOpen && g == null) { Text("SETTINGS", Modifier.align(Alignment.TopEnd).windowInsetsPadding(WindowInsets.safeDrawing).padding(12.dp)
                .clip(RoundedCornerShape(8.dp)).clickable { settingsOpen = true }.padding(horizontal = 12.dp, vertical = 6.dp),
                style = MaterialTheme.typography.labelSmall, color = Color(0xFF8A8A93)) }
            // testing aid: the platform may name a game to start at once
            LaunchedEffect(autoStart) { if (autoStart != null) games.firstOrNull { it.title == autoStart }?.let { running = it to false } }
            running?.let { (rg, rs) -> if (gameScreen != null) key(rg.id) { gameScreen(rg, rs) { running = null } } }
            if (settingsOpen) SettingsScreen(version, onClose = { settingsOpen = false }, platformRows = settingsRows)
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
fun SettingsScreen(version: String, onClose: () -> Unit, topPad: androidx.compose.ui.unit.Dp = 0.dp, platformRows: androidx.compose.foundation.lazy.LazyListScope.() -> Unit) {
    val versionFocus = remember { FocusRequester() }
    MenuPad.Handler { b -> if (b == MenuButton.A || b == MenuButton.B || b == MenuButton.START) onClose(); true }
    Box(Modifier.fillMaxSize().background(Color.Black).onPreviewKeyEvent { e -> if (e.key == Key.ButtonB || e.key == Key.Back) { if (e.type == KeyEventType.KeyUp) onClose(); true } else false }) {
        SpaceBackdrop(starScroll, 64.dp)
        Box(Modifier.fillMaxSize().windowInsetsPadding(WindowInsets.safeDrawing).padding(top = topPad)) {
            SettingsFrame(version, { Box(Modifier.size(64.dp)) }, versionFocus, onVersion = {}) { firstRow ->
                item { ButtonRow("SETTINGS", "CLOSE", firstRow, chosen = MenuPad.used, onClick = onClose) }
                platformRows()
            }
        }
    }
}
