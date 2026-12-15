package com.noryan.nebulos.ui

import com.noryan.nebulos.api.ui.CoverGlow
import com.noryan.nebulos.api.ui.glowRings
import com.noryan.nebulos.api.ui.coverGlow
import android.content.Intent
import android.net.Uri
import android.os.Environment
import android.provider.Settings
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.Image
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.layout.layout
import androidx.compose.ui.layout.positionInParent
import androidx.compose.ui.layout.LayoutCoordinates
import androidx.compose.ui.layout.onGloballyPositioned
import androidx.compose.ui.layout.onSizeChanged
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.zIndex
import androidx.compose.ui.graphics.asAndroidBitmap
import androidx.compose.animation.core.animateFloat
import kotlinx.coroutines.launch
import androidx.compose.foundation.interaction.collectIsFocusedAsState
import androidx.core.graphics.drawable.toBitmap
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.clickable
import androidx.compose.foundation.focusable
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.input.key.*
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.noryan.nebulos.BuildConfig
import com.noryan.nebulos.CoreBootstrap
import com.noryan.nebulos.MainViewModel
import com.noryan.nebulos.R
import com.noryan.nebulos.api.System
import com.noryan.nebulos.Setup
import com.noryan.nebulos.data.CoreRouter
import com.noryan.nebulos.data.CoreRows
import com.noryan.nebulos.data.FolderSearch
import com.noryan.nebulos.data.CoreSetup
import com.noryan.nebulos.data.GameEntity
import com.noryan.nebulos.ui.components.ExpandBox
import com.noryan.nebulos.ui.components.FocusLine
import com.noryan.nebulos.ui.components.LocalListIndent
import com.noryan.nebulos.ui.components.OptionButton
import com.noryan.nebulos.ui.components.PixelIconButton
import com.noryan.nebulos.ui.components.PlainTextButton
import com.noryan.nebulos.ui.components.PixelIcons
import com.noryan.nebulos.ui.components.SubMenu
import com.noryan.nebulos.ui.components.TabButton
import com.noryan.nebulos.data.CollectionRules
import androidx.activity.compose.BackHandler
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.lazy.LazyListScope
import androidx.compose.material3.pulltorefresh.PullToRefreshBox
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.GridItemSpan
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items as gridItems
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.focusGroup
import androidx.compose.ui.focus.focusProperties
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.layout.ContentScale
import com.noryan.nebulos.data.BoxArt

fun systemLabel(s: System): String = when (s) {
    System.NES -> "NES"; System.SNES -> "SNES"; System.N64 -> "N64"; System.GB -> "GameBoy"; System.GBC -> "GameBoy Color"
    System.GBA -> "GBA"; System.NDS -> "DS"; System.N3DS -> "3DS"; System.GAMECUBE -> "GameCube"; System.WII -> "Wii"
    System.WIIU -> "Wii U"; System.SWITCH -> "Switch"; System.SWITCH2 -> "Switch 2"; System.PS1 -> "PS1"; System.PS2 -> "PS2"; System.PSP -> "PSP"
    System.GENESIS -> "Genesis"; System.MASTER_SYSTEM -> "Master System"; System.PCE -> "PC Engine"; System.ATARI -> "Atari"
    System.ARCADE -> "Arcade"; System.OTHER -> "Other"
}

internal fun openAllFilesAccess(ctx: android.content.Context) {
    runCatching { ctx.startActivity(Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, Uri.parse("package:${ctx.packageName}")).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) }
        .onFailure { runCatching { ctx.startActivity(Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) } }
}

@Composable
private fun rememberAllFilesGranted(): State<Boolean> {
    val st = remember { mutableStateOf(Environment.isExternalStorageManager()) }
    val owner = androidx.lifecycle.compose.LocalLifecycleOwner.current
    DisposableEffect(owner) {
        val ob = androidx.lifecycle.LifecycleEventObserver { _, e -> if (e == androidx.lifecycle.Lifecycle.Event.ON_RESUME) st.value = Environment.isExternalStorageManager() }
        owner.lifecycle.addObserver(ob); onDispose { owner.lifecycle.removeObserver(ob) }
    }
    return st
}

private fun sysOf(g: GameEntity) = runCatching { System.valueOf(g.system) }.getOrNull()

@Composable
fun NebulosRoot(vm: MainViewModel) {
    val granted by vm.accessGranted.collectAsStateWithLifecycle()
    val setup by vm.setup.collectAsStateWithLifecycle()
    val romPicker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { it?.let(vm::pickRom) }
    val biosPicker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { it?.let(vm::pickBios) }
    val savePicker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { it?.let(vm::pickSave) }
    val owner = androidx.lifecycle.compose.LocalLifecycleOwner.current
    DisposableEffect(owner) {
        val ob = androidx.lifecycle.LifecycleEventObserver { _, e -> if (e == androidx.lifecycle.Lifecycle.Event.ON_RESUME) vm.refreshAccess() }
        owner.lifecycle.addObserver(ob); onDispose { owner.lifecycle.removeObserver(ob) }
    }
    androidx.compose.material3.Surface(Modifier.fillMaxSize(), color = MaterialTheme.colorScheme.background, contentColor = MaterialTheme.colorScheme.onBackground) {
        Box(Modifier.fillMaxSize().safeDrawingPadding()) {
            val s = setup
            when {
                !granted -> AccessScreen()
                s is Setup.Searching -> SearchingScreen(s.kind)
                s is Setup.Choose -> {
                    val roms = s.kind == FolderSearch.Kind.ROMS
                    ChooseScreen(s.kind, s.candidates, s.cancellable,
                        onChoose = { if (roms) vm.chooseRom(it) else vm.chooseBios(it) },
                        onSearchAgain = { if (roms) vm.startRomSearch() else vm.searchBios(first = !s.cancellable) },
                        onPick = { if (roms) romPicker.launch(null) else biosPicker.launch(null) },
                        onSkipOrCancel = { if (roms) vm.cancelSetup() else vm.skipBios() })
                }
                s is Setup.ChooseSave -> SaveChooseScreen(s.candidates, s.cancellable, onChoose = vm::chooseSave, onSearchAgain = vm::searchSaveAgain,
                    onPick = { savePicker.launch(null) }, onCancel = vm::cancelSetup)
                s is Setup.NotFound -> NotFoundScreen(s.cancellable, onPick = { romPicker.launch(null) }, onSearchAgain = { vm.startRomSearch() }, onCancel = vm::cancelSetup)
                else -> MainScreen(vm, pickSave = { savePicker.launch(null) })
            }
            LaunchProgressScreen(vm)
            SyncSplash(vm)
            BootIntro()
        }
    }
}

/** Full-screen loading screen while a heavy core (Switch) gets memory ready: progress bar, the current step, and the steps so far. B cancels. */
@Composable
private fun LaunchProgressScreen(vm: MainViewModel) {
    val p by vm.launchProgress.collectAsStateWithLifecycle()
    val cur = p ?: return
    BackHandler { vm.cancelLaunch() }
    Box(Modifier.fillMaxSize().background(MaterialTheme.colorScheme.background).pointerInput(Unit) { detectTapGestures { } }, contentAlignment = Alignment.Center) {
        Column(Modifier.fillMaxWidth(0.8f), horizontalAlignment = Alignment.CenterHorizontally) {
            Text("LOADING", style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.primary)
            Text(cur.title.uppercase(), Modifier.padding(top = 6.dp, bottom = 24.dp), style = MaterialTheme.typography.titleMedium, color = MaterialTheme.colorScheme.onBackground, textAlign = androidx.compose.ui.text.style.TextAlign.Center, maxLines = 2)
            Box(Modifier.fillMaxWidth().height(22.dp).border(2.dp, androidx.compose.ui.graphics.Color(0xFF2A2A31)).padding(3.dp)) {
                Box(Modifier.fillMaxHeight().fillMaxWidth(cur.fraction.coerceIn(0f, 1f)).background(androidx.compose.ui.graphics.Color(0xFFFF6B4A)))
            }
            Text("${(cur.fraction * 100).toInt().coerceIn(0, 100)}%", Modifier.padding(top = 6.dp), style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
            Text(cur.message, Modifier.padding(top = 20.dp), style = MaterialTheme.typography.titleSmall, color = MaterialTheme.colorScheme.onBackground, textAlign = androidx.compose.ui.text.style.TextAlign.Center, maxLines = 2)
            Column(Modifier.padding(top = 18.dp).fillMaxWidth(), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                cur.steps.dropLast(1).forEach { Text("OK  $it", style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurfaceVariant, maxLines = 1) }
            }
            Text(coloredKeyHint("B CANCEL"), Modifier.padding(top = 26.dp), style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
        }
    }
}

/** Shown while Accreator is syncing this device: blocks everything so nobody touches or unplugs it. */
@Composable
private fun SyncSplash(vm: MainViewModel) {
    val info by vm.syncInfo.collectAsStateWithLifecycle()
    val cur = info ?: return
    BackHandler { }
    val focus = remember { FocusRequester() }
    LaunchedEffect(Unit) { runCatching { focus.requestFocus() } }
    Box(Modifier.fillMaxSize().background(MaterialTheme.colorScheme.background).focusRequester(focus).focusable()
        .onPreviewKeyEvent { true }.pointerInput(Unit) { detectTapGestures { } }, contentAlignment = Alignment.Center) {
        Column(Modifier.fillMaxWidth(0.8f), horizontalAlignment = Alignment.CenterHorizontally) {
            Text("SYNCING", style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.primary)
            Text("DON'T TOUCH OR UNPLUG YOUR NOVA", Modifier.padding(top = 6.dp, bottom = 24.dp), style = MaterialTheme.typography.titleMedium, color = MaterialTheme.colorScheme.onBackground, textAlign = androidx.compose.ui.text.style.TextAlign.Center)
            Box(Modifier.fillMaxWidth().height(22.dp).border(2.dp, androidx.compose.ui.graphics.Color(0xFF2A2A31)).padding(3.dp)) {
                val f = if (cur.total > 0) (cur.n - 1).coerceAtLeast(0).toFloat() / cur.total else 0f
                Box(Modifier.fillMaxHeight().fillMaxWidth(f.coerceIn(0f, 1f)).background(androidx.compose.ui.graphics.Color(0xFFFF6B4A)))
            }
            if (cur.game.isNotEmpty()) Text(cur.game.uppercase(), Modifier.padding(top = 20.dp), style = MaterialTheme.typography.titleSmall, color = MaterialTheme.colorScheme.onBackground, textAlign = androidx.compose.ui.text.style.TextAlign.Center, maxLines = 2)
            if (cur.total > 0) Text("GAME ${cur.n.coerceAtLeast(1)} OF ${cur.total}", Modifier.padding(top = 6.dp), style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
        }
    }
}

private var bootShown = false

/** Start-up animation, once per run of the app: the logo fades and grows in on black, a chime plays, then it fades away (a touch ends it early). */
@Composable
private fun BootIntro() {
    var show by remember { mutableStateOf(!bootShown) }
    if (!show) return
    val a = remember { androidx.compose.animation.core.Animatable(0f) }
    val sc = remember { androidx.compose.animation.core.Animatable(0.75f) }
    LaunchedEffect(Unit) {
        bootShown = true
        com.noryan.nebulos.system.Sfx.play(com.noryan.nebulos.system.Sfx.Kind.BOOT)
        kotlinx.coroutines.coroutineScope {
            this.launch { sc.animateTo(1f, androidx.compose.animation.core.tween(1300, easing = androidx.compose.animation.core.LinearOutSlowInEasing)) }
            this.launch {
                a.animateTo(1f, androidx.compose.animation.core.tween(500))
                kotlinx.coroutines.delay(600)
                a.animateTo(0f, androidx.compose.animation.core.tween(450))
            }
        }
        show = false
    }
    Box(Modifier.fillMaxSize().background(androidx.compose.ui.graphics.Color.Black).pointerInput(Unit) { detectTapGestures { show = false } }, contentAlignment = Alignment.Center) {
        Column(Modifier.graphicsLayer { alpha = a.value; scaleX = sc.value; scaleY = sc.value }, horizontalAlignment = Alignment.CenterHorizontally) {
            LogoMark(180)
            Text("NEBULOS", Modifier.padding(top = 8.dp), style = MaterialTheme.typography.titleLarge, color = MaterialTheme.colorScheme.primary)
        }
    }
}

@Composable
internal fun LogoMark(size: Int) {
    Image(painterResource(R.drawable.ic_launcher_foreground), null, Modifier.size(size.dp))
}

@Composable
private fun MainScreen(vm: MainViewModel, pickSave: () -> Unit) {
    val collections by vm.collections.collectAsStateWithLifecycle()
    val saved by vm.selectedTab.collectAsStateWithLifecycle()
    val settingsOpen by vm.settingsOpen.collectAsStateWithLifecycle()
    val editor by vm.editor.collectAsStateWithLifecycle()
    val scanning by vm.scanning.collectAsStateWithLifecycle()
    val n by vm.scanProgress.collectAsStateWithLifecycle()
    val cols = collections.orEmpty()
    val gameCount by vm.games.collectAsStateWithLifecycle()
    // A saved collection tab is only trusted once the DB has answered; a deleted collection falls back to GAMES (never written back here).
    val tab = if (collections == null) saved else CollectionRules.resolveTab(saved, cols)
    var tabOpts by remember { mutableStateOf<TabOptions?>(null) }
    // True while controller focus is somewhere in the top bar (a tab or the +), false when it is down on a game.
    var tabsFocused by remember { mutableStateOf(false) }
    val tabFocus = remember { HashMap<Long, FocusRequester>() }
    val focusSeen = remember { mutableStateOf(false) }
    fun focusOf(id: Long) = tabFocus.getOrPut(id) { FocusRequester() }
    // Start on the selected tab (the first focus lands on a tab). Focus can only be taken once the window has it.
    val windowFocused = androidx.compose.ui.platform.LocalWindowInfo.current.isWindowFocused
    LaunchedEffect(windowFocused, collections != null) {
        if (windowFocused && collections != null && !focusSeen.value) {
            kotlinx.coroutines.delay(50)
            runCatching { focusOf(tab).requestFocus() }
        }
    }
    // Focus follows the screen that just closed: Settings -> the selected tab; the editor -> the tab it produced (or the + after a cancel).
    val plusFocus = remember { FocusRequester() }
    var closedSettings by remember { mutableStateOf(false) }
    var closedEditor by remember { mutableStateOf(false) }
    var sawSettings by remember { mutableStateOf(false) }
    var sawEditor by remember { mutableStateOf(false) }
    LaunchedEffect(settingsOpen) { if (settingsOpen) sawSettings = true else if (sawSettings) { sawSettings = false; closedSettings = true } }
    LaunchedEffect(editor != null) { if (editor != null) sawEditor = true else if (sawEditor) { sawEditor = false; closedEditor = true } }
    LaunchedEffect(closedSettings) { if (closedSettings) { closedSettings = false; runCatching { focusOf(tab).requestFocus() } } }
    LaunchedEffect(closedEditor, tab, cols) {
        if (closedEditor) {
            if (tab != CollectionRules.GAMES_TAB) { closedEditor = false; runCatching { focusOf(tab).requestFocus() } }
            else { kotlinx.coroutines.delay(250); closedEditor = false; runCatching { plusFocus.requestFocus() } }
        }
    }
    var lastOpts by remember { mutableStateOf<Long?>(null) }
    LaunchedEffect(tabOpts) {
        val o = tabOpts
        if (o != null) lastOpts = o.id
        else lastOpts?.let { id -> lastOpts = null; if (editor == null) runCatching { focusOf(id).requestFocus() } }
    }
    LaunchedEffect(cols, editor, settingsOpen) {
        val o = tabOpts
        if (o != null && (editor != null || cols.none { it.id == o.id })) tabOpts = null
    }
    // BACK (the B button), Start and X open Settings (which lists the device's apps first) from the home screen; Back closes Settings and the editor again.
    BackHandler {
        when {
            editor != null -> vm.cancelEditor()
            tabOpts != null -> tabOpts = null
            else -> vm.toggleSettings()
        }
    }
    // Bottom bar: [GAMES] [+] and the collection tabs (they scroll when there are many; focus
    // scrolls them into view). Visual order matches the L1/R1 cycle. B (Back) opens Settings, X and Y do nothing on a tab; a long press on a collection
    // tab (touch) still opens that collection's own options.
    val newOpen = editor != null && editor?.collectionId == null
    val showSel = !settingsOpen && !newOpen
    val bottomTabs: @Composable (Modifier) -> Unit = { m -> if (cols.isNotEmpty() || scanning) Row(m.fillMaxWidth().padding(horizontal = 16.dp, vertical = 6.dp).onFocusChanged { tabsFocused = it.hasFocus }, verticalAlignment = Alignment.CenterVertically) {
        Row(Modifier.weight(1f), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Row(Modifier.weight(1f, fill = false).horizontalScroll(rememberScrollState()), verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                cols.forEach { c ->
                    TabButton(CollectionRules.tabLabel(c.name), selected = showSel && tab == c.id,
                        modifier = Modifier.focusRequester(focusOf(c.id)).widthIn(min = 90.dp, max = 200.dp),
                        onLongPress = { tabOpts = if (tabOpts?.id == c.id) null else TabOptions(c.id, TabOptions.Mode.MENU) }) {
                        tabOpts = null; vm.selectTab(c.id)
                    }
                }
            }
        }
        if (scanning) Text("SCANNING $n", Modifier.padding(start = 18.dp), style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.primary, maxLines = 1, softWrap = false)
    } }
    // The Timeline has the whole screen, so the selected game sits in its exact centre: what would take a slice off the top or bottom floats over it instead.
    val timelineShowing = editor == null && !settingsOpen
    Box(Modifier.fillMaxSize()) {
    Column(
        Modifier.fillMaxSize().onPreviewKeyEvent { e ->
            focusSeen.value = true
            false
        }
    ) {
        val notice by vm.crashNotice.collectAsStateWithLifecycle()
        notice?.let { (title, hint) ->
            Column {
                FocusLine(title, onClick = vm::dismissCrashNotice, style = MaterialTheme.typography.titleSmall)
                Text(hint, Modifier.padding(start = 16.dp, end = 16.dp, bottom = 6.dp), style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
            }
        }
        Row(Modifier.weight(1f).fillMaxWidth()) {
            Box(Modifier.weight(1f).fillMaxHeight()) {
                when {
                    editor != null -> CollectionEditorScreen(vm)
                    settingsOpen -> Column(Modifier.fillMaxSize()) {
                        com.noryan.nebulos.api.ui.StatusHeader(MaterialTheme.typography.titleMedium.fontFamily!!, MaterialTheme.typography.titleMedium.fontSize,
                            Modifier.padding(start = 16.dp, end = 16.dp, top = 6.dp))
                        Box(Modifier.weight(1f).fillMaxWidth()) { SettingsTab(vm, pickSave) }
                    }
                    tab == CollectionRules.GAMES_TAB -> GameList(vm, null)
                    else -> GameList(vm, tab)
                }
            }
        }
        tabOpts?.let { o -> cols.firstOrNull { it.id == o.id }?.let { c -> CollectionOptions(vm, c, o.mode, { tabOpts = o.copy(mode = it) }, { tabOpts = null }) } }
        if (!timelineShowing) bottomTabs(Modifier)
    }
    if (timelineShowing) Box(Modifier.align(Alignment.BottomStart).fillMaxWidth()) { bottomTabs(Modifier) }
    }
}

/** The home screen's games: the timeline with its box art, the only view. [collectionId] narrows it to one collection's games. */
@OptIn(androidx.compose.material3.ExperimentalMaterial3Api::class, androidx.compose.ui.ExperimentalComposeUiApi::class)
@Composable
private fun GameList(vm: MainViewModel, collectionId: Long?) {
    val ctx = LocalContext.current
    val all by vm.games.collectAsStateWithLifecycle()
    val members by vm.members.collectAsStateWithLifecycle()
    val tick by vm.prefsTick.collectAsStateWithLifecycle()
    val scanning by vm.scanning.collectAsStateWithLifecycle()
    // A / tap on a game shows START (and RESUME when it has a save state) over its cover instead of launching at once.
    var launchFor by remember(collectionId) { mutableStateOf<Long?>(null) }
    var launchResume by remember(collectionId) { mutableStateOf(false) }
    val launchFocus = remember { androidx.compose.ui.focus.FocusRequester() }
    LaunchedEffect(launchFor) { if (launchFor != null) runCatching { launchFocus.requestFocus() } }
    BackHandler(enabled = launchFor != null) { launchFor = null }
    // Where each cover is on screen: the buttons are drawn over the opened game's.
    val tileCoords = remember { HashMap<Long, LayoutCoordinates>() }
    // A game no installed core can run is not listed at all (only what can be played).
    val games = (if (collectionId == null) all else CollectionRules.gamesOf(all, members[collectionId].orEmpty())).filter { vm.coreFor(it) != null }
    if (collectionId == null && games.isEmpty()) {
        Box(Modifier.fillMaxSize(), contentAlignment = Alignment.Center) {
            Text(if (scanning) "SCANNING..." else "NO GAMES YET\nRun the Nebulos Mac builder to add games.", textAlign = TextAlign.Center,
                style = MaterialTheme.typography.bodyLarge, color = MaterialTheme.colorScheme.onSurfaceVariant)
        }
        return
    }
    // One timeline for each series that has games here, Zelda above Metroid.
    val specs = remember(games, tick) { TIMELINE_SPECS.filter { sp -> games.any(sp.owns) }.ifEmpty { listOf(ZELDA_TIMELINE) } }
    val depthMode = vm.depthMode.collectAsStateWithLifecycle().value
    val tileFocus = remember { HashMap<Long, FocusRequester>() }
    var lastTile by remember { mutableStateOf<Long?>(null) }
    // Every selection on every screen glows in the colours of the last selected game's cover.
    LaunchedEffect(lastTile, tick, games) {
        val g = games.firstOrNull { it.id == lastTile } ?: return@LaunchedEffect
        CoverGlow.set(ctx, edgeColors(BoxArt.loadCleanSquare(ctx, g) ?: BoxArt.loadSquare(ctx, g) ?: BoxArt.load(ctx, g)))
    }
    val sheetOpen = launchFor != null
    LaunchedEffect(sheetOpen) {
        if (!sheetOpen) lastTile?.let { id -> kotlinx.coroutines.delay(60); runCatching { tileFocus[id]?.requestFocus() } }
    }
    fun openGame(g: GameEntity) {
        lastTile = g.id
        if (launchFor == g.id) launchFor = null
        else if (vm.coreFor(g) == null) { launchFor = null; vm.launch(ctx, g) }
        else { launchResume = vm.hasSaveState(ctx, g); launchFor = g.id }
    }
    Box(Modifier.fillMaxSize()) {
        // Pull down (touch) to reload the game list; the spinner shows while the scan runs.
        androidx.compose.runtime.CompositionLocalProvider(LocalTileCoords provides tileCoords) {
            PullToRefreshBox(isRefreshing = scanning, onRefresh = { vm.rescan() }, modifier = Modifier.fillMaxSize()) {
                androidx.compose.runtime.CompositionLocalProvider(LocalDepthIdleOnly provides (depthMode == 0)) {
                    TimelineView(specs, games, tick, tileFocus, onFocused = { lastTile = it.id }, onOpen = ::openGame)
                }
            }
        }
        // The buttons of the opened game, over its cover (focus stays on them; B or a tap elsewhere closes).
        if (sheetOpen) {
            val sg = games.firstOrNull { it.id == launchFor }
            if (sg != null) CoverButtons(sg.id, tileCoords, launchResume, launchFocus, onClose = { launchFor = null },
                onResume = { launchFor = null; vm.launch(ctx, sg) }, onStart = { launchFor = null; vm.launch(ctx, sg, fresh = launchResume) })
        }
    }
}

/** START, with RESUME above it when the game has a save state, drawn on the game's cover (which is dimmed behind them). */
@OptIn(androidx.compose.ui.ExperimentalComposeUiApi::class)
@Composable
private fun CoverButtons(
    id: Long, tiles: HashMap<Long, LayoutCoordinates>, resume: Boolean, launchFocus: FocusRequester,
    onClose: () -> Unit, onResume: () -> Unit, onStart: () -> Unit,
) {
    var host by remember { mutableStateOf<LayoutCoordinates?>(null) }
    var cover by remember(id) { mutableStateOf<androidx.compose.ui.geometry.Rect?>(null) }
    // The cover may still be growing or sliding into place (the Timeline does both by drawing, which reports no new position): follow it frame by frame.
    LaunchedEffect(id, host) {
        while (true) {
            androidx.compose.runtime.withFrameNanos { }
            val h = host; val t = tiles[id]
            if (h != null && h.isAttached && t != null && t.isAttached) cover = h.localBoundingBoxOf(t, clipBounds = false)
        }
    }
    // Opened by touch, the screen is in touch mode, where a button cannot take the focus: leave it, so the D-pad then works on these buttons and not on the covers behind.
    val input = androidx.compose.ui.platform.LocalInputModeManager.current
    LaunchedEffect(cover != null) { if (cover != null) runCatching { input.requestInputMode(androidx.compose.ui.input.InputMode.Keyboard); launchFocus.requestFocus() } }
    Box(Modifier.fillMaxSize().onGloballyPositioned { host = it }.pointerInput(Unit) { detectTapGestures { onClose() } }) {
        val r = cover ?: return@Box
        val density = androidx.compose.ui.platform.LocalDensity.current
        val w = with(density) { r.width.toDp() }
        val h = with(density) { r.height.toDp() }
        Column(
            Modifier.offset { androidx.compose.ui.unit.IntOffset(r.left.toInt(), r.top.toInt()) }.size(w, h)
                .clip(RoundedCornerShape(COVER_RADIUS)).background(Color(0xB3000000))
                .focusProperties { exit = { FocusRequester.Cancel } }.focusGroup()
                .pointerInput(Unit) { detectTapGestures { } }.padding(horizontal = w * 0.1f),
            verticalArrangement = Arrangement.spacedBy(16.dp, Alignment.CenterVertically),
        ) {
            // The first button is the one that continues: RESUME with a save state, else START.
            if (resume) CoverButton("RESUME", Modifier.focusRequester(launchFocus), onResume)
            CoverButton("START", if (resume) Modifier else Modifier.focusRequester(launchFocus), onStart)
        }
    }
}

/** A button on a game's cover: black with white text; the focused one has the selected game's glowing border, in the same colours. */
@Composable
private fun CoverButton(text: String, modifier: Modifier, onClick: () -> Unit) {
    val src = remember { androidx.compose.foundation.interaction.MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val shape = RoundedCornerShape(8.dp)
    Box(
        modifier.fillMaxWidth()
            .coverGlow(focused)
            .clip(shape).background(Color(0xFF0B0B0E))
            .border(androidx.compose.foundation.BorderStroke(2.dp, if (focused) Color.Transparent else Color(0xFF2A2A31)), shape)
            .clickable(interactionSource = src, indication = null, onClick = onClick)
            .padding(horizontal = 12.dp, vertical = 11.dp),
        contentAlignment = Alignment.Center,
    ) { Text(text, style = MaterialTheme.typography.titleSmall, color = Color.White, maxLines = 1) }
}

/** A setting with a few choices side by side in one pill, the chosen one outlined; only the one under the cursor is in coverglow. */
@Composable
internal fun SegmentedRow(label: String, options: List<String>, selected: Int, onSelect: (Int) -> Unit) {
    val pill = RoundedCornerShape(8.dp)
    Row(Modifier.fillMaxWidth()
        .heightIn(min = SettingRowHeight).padding(horizontal = 16.dp, vertical = 4.dp), verticalAlignment = Alignment.CenterVertically) {
        Text(label, Modifier.weight(1f), style = MaterialTheme.typography.titleMedium, color = MaterialTheme.colorScheme.onSurface)
        // The selector's own border is drawn behind the options, so the chosen one's outline lies on top of it, unbroken.
        Row(Modifier.background(Color(0xFF1B1B20), pill).drawBehind {
            val line = 2.dp.toPx()
            drawRoundRect(Color(0xFF2A2A31), topLeft = androidx.compose.ui.geometry.Offset(line / 2, line / 2), size = androidx.compose.ui.geometry.Size(size.width - line, size.height - line),
                cornerRadius = androidx.compose.ui.geometry.CornerRadius(8.dp.toPx() - line / 2), style = androidx.compose.ui.graphics.drawscope.Stroke(line))
        }) {
            options.forEachIndexed { i, text ->
                val src = remember { androidx.compose.foundation.interaction.MutableInteractionSource() }
                val focused by src.collectIsFocusedAsState()
                val on = i == selected
                Text(text, Modifier.coverGlow(focused, reach = 8.dp)
                    .border(androidx.compose.foundation.BorderStroke(2.dp, if (on && !focused) Color(0xFF8A8A93) else Color.Transparent), pill)
                    .onPreviewKeyEvent { e -> if (e.key == Key.ButtonA) { if (e.type == KeyEventType.KeyUp) onSelect(i); true } else false }
                    .clickable(interactionSource = src, indication = null) { onSelect(i) }
                    .padding(horizontal = 18.dp, vertical = 8.dp),
                    style = MaterialTheme.typography.titleSmall, color = if (on || focused) Color.White else Color(0xFF8A8A93), maxLines = 1)
            }
        }
    }
}

/** How far every coverglow colour is mixed toward white. */
private const val GLOW_LIGHTEN = 0.22f

/**
 * Like a TV's ambient backlight: the colours along the cover's edge, as nine stops round it clockwise from the right-hand edge (right, bottom-right, bottom, bottom-left, left, top-left, top,
 * top-right, right again), each brightened and lightened toward white so it glows. Null (a plain white halo) when the game has no art.
 */
private fun edgeColors(art: ImageBitmap?): List<Color>? {
    val src = art?.asAndroidBitmap() ?: return null
    val n = 24
    val bm = android.graphics.Bitmap.createScaledBitmap(src.copy(android.graphics.Bitmap.Config.ARGB_8888, false), n, n, true)
    fun avg(cx: Int, cy: Int): Color {
        var r = 0f; var g = 0f; var b = 0f; var c = 0
        for (y in cy - 3..cy + 3) for (x in cx - 3..cx + 3) {
            if (x !in 0 until n || y !in 0 until n) continue
            if (x in 3 until n - 3 && y in 3 until n - 3) continue      // only the outer band
            val p = bm.getPixel(x, y)
            if (android.graphics.Color.alpha(p) < 40) continue
            r += android.graphics.Color.red(p); g += android.graphics.Color.green(p); b += android.graphics.Color.blue(p); c++
        }
        if (c == 0) return Color.White
        val hsv = FloatArray(3)
        android.graphics.Color.RGBToHSV((r / c).toInt(), (g / c).toInt(), (b / c).toInt(), hsv)
        hsv[1] = (hsv[1] * 1.15f).coerceAtMost(1f); hsv[2] = hsv[2].coerceIn(0.92f, 1f)
        return androidx.compose.ui.graphics.lerp(Color(android.graphics.Color.HSVToColor(hsv)), Color.White, GLOW_LIGHTEN)
    }
    val m = n / 2; val e = n - 1
    val right = avg(e, m); val br = avg(e, e); val bottom = avg(m, e); val bl = avg(0, e); val left = avg(0, m); val tl = avg(0, 0); val top = avg(m, 0); val tr = avg(e, 0)
    return listOf(right, br, bottom, bl, left, tl, top, tr, right)
}

/** The focused Timeline game's halo: a soft glow (rings, each wider and fainter) of a steady size and brightness, and small god rays that come out from behind the cover, each in the colour of the border where it leaves, slowly swaying and breathing. */
@Composable
private fun HealingGlow(fade: Float, edge: List<Color>?) {
    val tr = androidx.compose.animation.core.rememberInfiniteTransition(label = "glow")
    val drift by tr.animateFloat(0f, 6.2832f, androidx.compose.animation.core.infiniteRepeatable(androidx.compose.animation.core.tween(7000, easing = androidx.compose.animation.core.LinearEasing)), label = "drift")
    // Every selection draws its own rays (this composable enters the composition each time a game is selected): evenly round the cover with some jitter.
    val rays = remember {
        val r = java.util.Random()
        List(RAY_COUNT) { floatArrayOf((it + 0.7f * r.nextFloat()) * 6.2832f / RAY_COUNT, (if (it % 3 == 0) 0.085f + 0.045f * r.nextFloat() else 0.025f + 0.03f * r.nextFloat()), 0.5f + 0.5f * r.nextFloat(), r.nextFloat() * 6.2832f, (1 + r.nextInt(2)).toFloat()) }   // angle, half width (radians), length, phase, speed (whole loops, so the 7 s cycle has no jump)
    }
    androidx.compose.foundation.Canvas(Modifier.fillMaxSize()) {
        val w = size.width; val h = size.height
        val mid = androidx.compose.ui.geometry.Offset(w / 2f, h / 2f)
        for (ray in rays) {
            val swing = kotlin.math.sin(drift * ray[4] + ray[3])
            val a = ray[0] + 0.035f * swing
            // how far the cover's (square) edge is from the middle in this direction, and how far past it the ray reaches
            val atEdge = (w / 2f) / maxOf(kotlin.math.abs(kotlin.math.cos(a)), kotlin.math.abs(kotlin.math.sin(a)))
            val end = atEdge + w * RAY_REACH * ray[2] * (0.85f + 0.15f * swing)
            val col = if (edge == null) Color.White else {
                val pos = (((a / 6.2832f) % 1f) + 1f) % 1f * (edge.size - 1)
                val i0 = pos.toInt().coerceAtMost(edge.size - 2)
                androidx.compose.ui.graphics.lerp(edge[i0], edge[i0 + 1], pos - i0)
            }
            val strength = fade * (0.75f + 0.25f * kotlin.math.sin(drift * ray[4] + ray[3] * 2f))
            // a wide faint beam with a narrower, brighter one inside it: soft sides without a blur
            for ((spread, alpha) in listOf(1.7f to 0.12f, 0.8f to 0.22f)) {
                val half = ray[1] * spread
                val far = end / kotlin.math.cos(half)
                val beam = androidx.compose.ui.graphics.Path().apply {
                    moveTo(mid.x, mid.y)
                    lineTo(mid.x + kotlin.math.cos(a - half) * far, mid.y + kotlin.math.sin(a - half) * far)
                    lineTo(mid.x + kotlin.math.cos(a + half) * far, mid.y + kotlin.math.sin(a + half) * far)
                    close()
                }
                drawPath(beam, androidx.compose.ui.graphics.Brush.radialGradient(
                    0f to col.copy(alpha = alpha * strength), atEdge / far to col.copy(alpha = alpha * strength), 1f to col.copy(alpha = 0f), center = mid, radius = far))
            }
        }
        glowRings(46 * 0.62.dp.toPx(), COVER_RADIUS.toPx(), CoverGlow.STRENGTH * fade)
        // the rings are thinnest right at the cover, which reads as a dark hairline: a solid band there (half of it under the cover) joins the glow to the art
        val join = if (edge == null) androidx.compose.ui.graphics.SolidColor(Color.White)
        else androidx.compose.ui.graphics.Brush.sweepGradient(*edge.mapIndexed { n, c -> n / (edge.size - 1f) to c }.toTypedArray(), center = mid)
        drawRoundRect(join, cornerRadius = androidx.compose.ui.geometry.CornerRadius(COVER_RADIUS.toPx()), alpha = 0.75f * fade, style = androidx.compose.ui.graphics.drawscope.Stroke(width = 4.dp.toPx()))
    }
}

/** The corner radius of the covers on the home screen (and of what is drawn on or round them). */
private val COVER_RADIUS = 22.dp

private const val RAY_COUNT = 12
private const val RAY_REACH = 0.24f     // the longest ray, past the cover's edge, as a part of the cover's width

/** From one cover's left edge to the next one's, in cover widths: the gap between them is half a cover. */
private const val COL_STEP = 1.5f

/** How large the timeline is drawn (the stars behind it are not affected): below 1 the camera stands further from it. */
private const val CAMERA_ZOOM = 0.9f

/**
 * One place on the Zelda timeline: [keys] are fragments of the game titles that sit here (a leading "=" = the whole title; empty = a blank placeholder for a game that is not in the
 * library yet; two or more = a stack of games the user flips through with up / down); [col]/[row] its cell (columns are [COL_STEP] tiles apart, the line runs through the gap between them).
 */
private class TimelineNode(val keys: List<String>, val col: Float, val row: Int)
/** A [TimelineNode] with the number of the timeline it is on (0 = the top one). */
private class TimelinePlace(val node: TimelineNode, val sec: Int)

private val ZELDA_NODES = listOf(
    TimelineNode(listOf("skyward sword"), 0f, 1), TimelineNode(listOf("minish cap"), 1f, 1), TimelineNode(listOf("=the legend of zelda - four swords"), 2f, 1) /* Four Swords (Anniversary Edition, DSiWare) */, TimelineNode(listOf("ocarina of time"), 3f, 1),
    // After Ocarina of Time the three branches run side by side, one game per column, in release order across all of them: Majora's Mask, Twilight Princess, Wind Waker, Phantom Hourglass,
    // Spirit Tracks, Four Swords Adventures, then A Link to the Past and what follows it. Each game stays on its own branch's line (top, middle or bottom).
    TimelineNode(listOf("wind waker"), 6f, 0), TimelineNode(listOf("a link to the past"), 10f, 1), TimelineNode(listOf("majora"), 4f, 2),
    TimelineNode(listOf("phantom hourglass"), 7f, 0), TimelineNode(listOf("spirit tracks"), 8f, 0),
    TimelineNode(listOf("twilight princess"), 5f, 2), TimelineNode(listOf("four swords adventures"), 9f, 2),
    // on from A Link to the Past
    TimelineNode(listOf("awakening"), 11f, 1), TimelineNode(listOf("oracle of ages", "oracle of seasons"), 12f, 1) /* a stack */, TimelineNode(listOf("a link between worlds"), 13f, 1),
    TimelineNode(listOf("triforce heroes", "tri force heroes"), 14f, 1), TimelineNode(listOf("echoes of wisdom"), 15f, 1), TimelineNode(listOf("=the legend of zelda"), 16f, 1), TimelineNode(listOf("adventure of link"), 17f, 1),
    // a separate line, two tiles of space after Zelda II
    TimelineNode(listOf("breath of the wild"), 18.43f, 1), TimelineNode(listOf("tears of the kingdom"), 19.43f, 1),
)
/** One collection's Timeline: its places, the lines between them (indexes into [nodes], earlier game to later) and which games belong to it. */
private class TimelineSpec(val nodes: List<TimelineNode>, val edges: List<Pair<Int, Int>>, val owns: (GameEntity) -> Boolean)

private val ZELDA_TIMELINE_OWNS: (GameEntity) -> Boolean = { it.title.startsWith("the legend of zelda", ignoreCase = true) }
/** Lines between nodes (indexes into [TIMELINE_NODES], from the earlier game to the later one). */
private val ZELDA_EDGES = listOf(0 to 1, 1 to 2, 2 to 3, 3 to 4, 3 to 5, 3 to 6, 4 to 7, 7 to 8, 6 to 9, 9 to 10,
    5 to 11, 11 to 12, 12 to 13, 13 to 14, 14 to 15, 15 to 16, 16 to 17, 18 to 19)

private val ZELDA_TIMELINE = TimelineSpec(ZELDA_NODES, ZELDA_EDGES, ZELDA_TIMELINE_OWNS)

/** Metroid, in the order the user chose: Metroid / Zero Mission (a stack), Prime, Prime 2, Prime 3, Metroid II / Samus Returns (a stack), Super Metroid, Other M, Prime 4, Fusion, Dread. One line. */
private val METROID_TIMELINE = TimelineSpec(
    listOf(
        TimelineNode(listOf("=metroid", "zero mission"), 0f, 1), TimelineNode(listOf("=metroid prime"), 1f, 1), TimelineNode(listOf("prime 2"), 2f, 1), TimelineNode(listOf("prime 3"), 3f, 1),
        TimelineNode(listOf("return of samus", "samus returns"), 4f, 1), TimelineNode(listOf("super metroid"), 5f, 1), TimelineNode(listOf("other m"), 6f, 1),
        TimelineNode(listOf("prime 4"), 7f, 1), TimelineNode(listOf("fusion"), 8f, 1), TimelineNode(listOf("dread"), 9f, 1),
    ),
    (0..8).map { it to it + 1 },
    { it.title.contains("metroid", ignoreCase = true) })

/** The series that have a Timeline, top to bottom. */
private val TIMELINE_SPECS = listOf(ZELDA_TIMELINE, METROID_TIMELINE)

/**
 * The Timeline view (Zelda games only for now): the games in the order of the Zelda timeline from left to right, joined by white lines (one tile long) that draw outward,
 * left to right, when the view opens. After Ocarina of Time the line splits into three (Wind Waker up, A Link to the Past straight on, Majora's Mask down), all three
 * in one column. The strip is wider than the screen: it scrolls sideways as the focus moves. A stack of games shares one place: up / down flips through it.
 */
/**
 * Darkens what is drawn (the covers and their lines, not the stars behind them) away from the selected game, which is always in the middle of the screen:
 * nothing at the edges of its square ([selected] wide), [EDGE_SHADE] black at the edges of the screen.
 */
private fun Modifier.edgeShade(selected: androidx.compose.ui.unit.Dp): Modifier = this
    .graphicsLayer { compositingStrategy = androidx.compose.ui.graphics.CompositingStrategy.Offscreen }      // a layer of its own, so SrcAtop below only touches its pixels
    .drawWithContent {
        drawContent()
        val w = size.width; val h = size.height
        val half = selected.toPx() / 2f
        val l = w / 2f - half; val r = w / 2f + half; val t = h / 2f - half; val b = h / 2f + half
        val none = Color.Transparent; val dark = Color.Black.copy(alpha = EDGE_SHADE)
        fun o(x: Float, y: Float) = androidx.compose.ui.geometry.Offset(x, y)
        // one four-cornered piece for each side of the square, out to that side of the screen; they meet on the lines from corner to corner
        fun side(a: androidx.compose.ui.geometry.Offset, b1: androidx.compose.ui.geometry.Offset, c: androidx.compose.ui.geometry.Offset, d: androidx.compose.ui.geometry.Offset, brush: androidx.compose.ui.graphics.Brush) =
            drawPath(androidx.compose.ui.graphics.Path().apply { moveTo(a.x, a.y); lineTo(b1.x, b1.y); lineTo(c.x, c.y); lineTo(d.x, d.y); close() }, brush, blendMode = androidx.compose.ui.graphics.BlendMode.SrcAtop)
        side(o(0f, 0f), o(l, t), o(l, b), o(0f, h), androidx.compose.ui.graphics.Brush.horizontalGradient(listOf(dark, none), startX = 0f, endX = l))
        side(o(w, 0f), o(r, t), o(r, b), o(w, h), androidx.compose.ui.graphics.Brush.horizontalGradient(listOf(none, dark), startX = r, endX = w))
        side(o(0f, 0f), o(w, 0f), o(r, t), o(l, t), androidx.compose.ui.graphics.Brush.verticalGradient(listOf(dark, none), startY = 0f, endY = t))
        side(o(0f, h), o(w, h), o(r, b), o(l, b), androidx.compose.ui.graphics.Brush.verticalGradient(listOf(none, dark), startY = b, endY = h))
    }

private const val EDGE_SHADE = 0.8f

/** How far from the middle line (1 = the top or bottom edge) the stars start to dim, and where they would be fully black. */
private const val STAR_COUNT = 138
private const val STAR_FADE_FROM = 0.4f
private const val STAR_FADE_TO = 0.92f

/** Deep-space backdrop for the Timeline: pure black and three layers of stars that drift slower than the strip (parallax) and twinkle. Every other star is white; the rest each have one of the coverglow colours of the games' covers. They fade to black toward the top and bottom of the screen. */
@Composable
private fun SpaceBackdrop(scroll: androidx.compose.foundation.ScrollState, extraTop: androidx.compose.ui.unit.Dp = 0.dp, games: List<GameEntity> = emptyList(), tick: Int = 0) {
    // The coverglow colours of every cover, one list per game with art; read off the UI thread, the stars are white until then.
    val ctx = LocalContext.current
    val palette by androidx.compose.runtime.produceState(emptyList<List<Color>>(), games, tick) {
        value = kotlinx.coroutines.withContext(kotlinx.coroutines.Dispatchers.Default) {
            games.mapNotNull { edgeColors(BoxArt.loadCleanSquare(ctx, it) ?: BoxArt.loadSquare(ctx, it) ?: BoxArt.load(ctx, it)) }
        }
    }
    // which cover and which of its colours each star takes: picked once, so a star keeps its colour
    val picks = remember { val r = java.util.Random(11); List(STAR_COUNT) { r.nextInt(Int.MAX_VALUE) to r.nextInt(Int.MAX_VALUE) } }
    val stars = remember {
        val r = java.util.Random(7)
        List(STAR_COUNT) { floatArrayOf(r.nextFloat(), r.nextFloat(), 0.5f + r.nextFloat() * 1.3f, r.nextInt(3).toFloat(), r.nextFloat() * 6.28f, r.nextInt(5).toFloat()) }
    }
    val tw by androidx.compose.animation.core.rememberInfiniteTransition(label = "stars").animateFloat(0f, 6.2832f,
        androidx.compose.animation.core.infiniteRepeatable(androidx.compose.animation.core.tween(6000, easing = androidx.compose.animation.core.LinearEasing)), label = "tw")
    androidx.compose.foundation.Canvas(Modifier.fillMaxWidth().fillMaxHeight().layout { m, c -> val extra = extraTop.roundToPx(); val pl = m.measure(c.copy(maxHeight = c.maxHeight + extra, minHeight = c.maxHeight + extra)); layout(pl.width, pl.height - extra) { pl.place(0, -extra) } }) {
        drawRect(androidx.compose.ui.graphics.Brush.verticalGradient(listOf(Color.Black, Color.Black, Color.Black)))
        val w = size.width; val h = size.height
        val sx = scroll.value.toFloat()
        val speeds = floatArrayOf(0.03f, 0.07f, 0.13f)      // how far each star layer follows the scroll (halved)
        val midY = (h + extraTop.toPx()) / 2f; val halfY = h - midY   // the middle of the visible screen (the canvas reaches extraTop above it)
        stars.forEachIndexed { i, s ->
            val layer = s[3].toInt()
            val x = (((s[0] * w - sx * speeds[layer]) % w) + w) % w
            val a = (0.45f + 0.55f * (0.5f + 0.5f * kotlin.math.sin(tw * (1 + layer) + s[4]))) * (0.5f + 0.25f * layer)
            val y = s[1] * h
            // full brightness across the middle, dimming toward the top and bottom only (not the sides)
            val edge = ((kotlin.math.abs(y - midY) / halfY - STAR_FADE_FROM) / (STAR_FADE_TO - STAR_FADE_FROM)).coerceIn(0f, 1f)
            val fade = 1f - edge * edge * (3f - 2f * edge)
            val cover = if (i % 2 == 0 || palette.isEmpty()) null else palette[picks[i].first % palette.size]   // half of them stay white
            val colour = cover?.let { it[picks[i].second % it.size] } ?: Color.White
            drawCircle(colour.copy(alpha = a.coerceIn(0f, 1f) * fade), s[2] * (0.6f + 0.3f * layer) * density, androidx.compose.ui.geometry.Offset(x, y))
        }
    }
}

/** The game the Timeline last had selected: kept outside the screen so coming back from Settings (or a game) opens on the same place. */
private var lastTimelineGame: Long? = null

@Composable
private fun TimelineView(specs: List<TimelineSpec>, games: List<GameEntity>, tick: Int, tileFocus: HashMap<Long, FocusRequester>, onFocused: (GameEntity) -> Unit, onOpen: (GameEntity) -> Unit) {
    val ctx = LocalContext.current
    // All the timelines are on one screen, one below the other (the first spec on top). Every place gets a global index; [Place.sec] is the timeline it belongs to.
    val places = remember(specs) { specs.flatMapIndexed { si, sp -> sp.nodes.map { TimelinePlace(it, si) } } }
    val edges = remember(specs) { var off = 0; specs.flatMap { sp -> sp.edges.map { (a, b) -> (a + off) to (b + off) }.also { off += sp.nodes.size } } }
    val owned = remember(specs, games) { specs.map { sp -> games.filter(sp.owns) } }
    // For each place the games that fit its fragments (the shortest title for a fragment: the original, not its 3D / HD remake)
    val found = remember(owned) {
        places.map { pl ->
            val mine = owned[pl.sec]
            pl.node.keys.mapNotNull { k ->
                if (k.startsWith("=")) mine.firstOrNull { it.title.lowercase() == k.substring(1) }
                else mine.filter { it.title.lowercase().contains(k) }.minByOrNull { it.title.length }
            }
        }
    }
    val stages = remember { edges.maxOf { places[it.first].node.col }.toInt() + 1 }
    val draw = remember { androidx.compose.animation.core.Animatable(0f) }
    LaunchedEffect(Unit) { draw.animateTo(1f, androidx.compose.animation.core.tween(stages * 260, easing = androidx.compose.animation.core.LinearEasing)) }
    // Take focus for the first game as soon as its tile exists (a cold start composes the strip before the tiles can be focused, so retry a few times).
    LaunchedEffect(found) {
        val back = lastTimelineGame
        val g = found.firstOrNull { l -> back != null && l.any { it.id == back } }?.first() ?: found.firstOrNull { it.isNotEmpty() }?.first() ?: return@LaunchedEffect
        repeat(30) {
            kotlinx.coroutines.delay(80)
            if (runCatching { tileFocus[g.id]?.requestFocus() }.getOrNull() == true) return@LaunchedEffect
        }
    }
    val tilt = remember { mutableStateOf(androidx.compose.ui.geometry.Offset.Zero) }     // the covers never move with the device: the accelerometer is not read
    var selected by remember { mutableStateOf(found.indexOfFirst { l -> lastTimelineGame != null && l.any { it.id == lastTimelineGame } }.coerceAtLeast(0)) }      // the focused place (index into places); starts on the game that was selected before
    // The selection moves only when Nebulos itself moves it. Android hands the focus to the leftmost cover on the screen when the home screen comes back
    // from a game, which used to select a game two places to the left: such focus is sent back to the selected cover (and the camera is centred again).
    val wanted = remember { intArrayOf(-1) }
    var recentre by remember { mutableStateOf(0) }
    fun focusPlace(i: Int) { wanted[0] = i; runCatching { tileFocus[found[i][0].id]?.requestFocus() } }
    var grown by remember { mutableStateOf(-1) }     // the place shown at the selected size: set once the camera has centred it     // false until a tile takes focus: until then every tile shows at the unselected size, so the selected one grows (with its art zoom) when it is focused
    val scroll = rememberScrollState()
    val firstScroll = remember { booleanArrayOf(true) }
    val density = androidx.compose.ui.platform.LocalDensity.current
    androidx.compose.foundation.layout.BoxWithConstraints(Modifier.fillMaxSize()) {
        val nearTile = minOf(maxWidth / 5.2f, (maxHeight - 74.dp) / 4.1f) * 1.32f      // a cover's size before the camera's distance
        val tile = nearTile * CAMERA_ZOOM
        val vgap = -tile * 0.4f      // negative: the top and bottom lines sit 0.6 of a tile from the middle one, closer than a tile (the games are spread along the line instead)
        val sidePad = (maxWidth - tile) / 2f          // room on both ends so even the first and last game can sit in the middle of the screen
        val stripW = tile * (places.maxOf { it.node.col } * COL_STEP + 2f)
        val contentW = sidePad * 2 + stripW
        val secStep = maxOf(nearTile * 2.15f, (maxHeight + nearTile) / 2f + 8.dp) * 1.5f * CAMERA_ZOOM       // from one timeline's middle line to the next one's: far enough that the next middle line stays off the screen
        fun xOf(col: Float) = sidePad + tile * (col * COL_STEP)
        fun yOf(sec: Int, row: Int) = secStep * sec.toFloat() + (tile + vgap) * row.toFloat()
        // The focused game is kept in the middle of the screen sideways. Up and down it stays put (the middle line is already centred); only when a game on the top or
        // bottom branch grows (it gets 50 % bigger) is the strip nudged just far enough that the game is not cut off.
        LaunchedEffect(selected, scroll.maxValue) {
            val target = (xOf(places[selected].node.col) + tile / 2f - maxWidth / 2f).let { with(density) { it.roundToPx() } }.coerceIn(0, scroll.maxValue)
            // The camera moves first; only when it has arrived does the selected game grow (the old one shrinks at once). Moving quickly, the camera keeps up and the growing waits for a pause.
            if (firstScroll[0] && scroll.maxValue > 0) { firstScroll[0] = false; scroll.scrollTo(target); grown = selected; return@LaunchedEffect }      // coming back: no sweep from the start
            grown = -1
            scroll.animateScrollTo(target, androidx.compose.animation.core.tween(220, easing = androidx.compose.animation.core.FastOutSlowInEasing))
            firstScroll[0] = false
            grown = selected
        }
        LaunchedEffect(recentre) {
            if (recentre == 0) return@LaunchedEffect
            kotlinx.coroutines.delay(60)      // after the scroll that the stray focus itself asked for
            val target = (xOf(places[selected].node.col) + tile / 2f - maxWidth / 2f).let { with(density) { it.roundToPx() } }.coerceIn(0, scroll.maxValue)
            scroll.scrollTo(target)
            grown = selected
        }
        // The whole strip slides up or down so the selected game is always in the middle of the screen (the middle line is already there).
        val shiftTarget = maxHeight / 2f - (yOf(places[selected].sec, places[selected].node.row) + tile / 2f)
        val shift by androidx.compose.animation.core.animateDpAsState(shiftTarget, androidx.compose.animation.core.tween(200), label = "shift")
        SpaceBackdrop(scroll, 64.dp, games, tick)      // reaches up behind the HUD bar, which has no background of its own
        // Moving between places: left / right go to the previous / next game in time within the current timeline, whichever line it is on (every place has its own column, so the columns are the
        // order). Up / down go to the timeline above / below (the nearest game by column); on a stack they flip it first and leave it only past its first / last game. Places with no game are skipped.
        fun hop(down: Boolean): Boolean {
            val cur = places[selected]
            val sec = cur.sec + if (down) 1 else -1
            val to = places.indices.filter { places[it].sec == sec && found[it].isNotEmpty() }
                .minWithOrNull(compareBy({ kotlin.math.abs(places[it].node.col - cur.node.col) }, { places[it].node.col })) ?: return false
            focusPlace(to)
            return true
        }
        fun neighbour(key: Key): Int? {
            val cur = places[selected]
            val idx = places.indices.filter { found[it].isNotEmpty() && it != selected && places[it].sec == cur.sec }
            return when (key) {
                Key.DirectionRight -> idx.filter { places[it].node.col > cur.node.col }.minByOrNull { places[it].node.col }
                Key.DirectionLeft -> idx.filter { places[it].node.col < cur.node.col }.maxByOrNull { places[it].node.col }
                else -> null
            }
        }
        val nav = Modifier.onPreviewKeyEvent { e ->
            val up = e.key == Key.DirectionUp; val down = e.key == Key.DirectionDown
            if (!(e.key == Key.DirectionLeft || e.key == Key.DirectionRight || up || down)) return@onPreviewKeyEvent false
            if ((up || down) && found[selected].size > 1) return@onPreviewKeyEvent false      // a stack's own handler flips it, or calls hop() at its ends
            if (up || down) { if (e.type == KeyEventType.KeyDown) hop(down); return@onPreviewKeyEvent true }
            val to = neighbour(e.key)
            if (e.type == KeyEventType.KeyDown && to != null) focusPlace(to)
            true
        }
        Box(Modifier.fillMaxSize().then(nav).edgeShade(tile * 1.5f).horizontalScroll(scroll)) {
            Box(Modifier.width(contentW).fillMaxHeight().offset(y = shift)) {
                androidx.compose.foundation.Canvas(Modifier.fillMaxSize()) {
                    val stroke = 4.dp.toPx()
                    edges.forEach { (a, b) ->
                        val pf = places[a]; val pt = places[b]; val from = pf.node; val to = pt.node
                        val p = (draw.value * stages - from.col.toInt()).coerceIn(0f, 1f)
                        if (p > 0f) {
                            // A line to another row leaves along its own row after a short slant just past the first tile, then runs flat to the next game.
                            val x0 = (xOf(from.col) + tile).toPx(); val y0 = (yOf(pf.sec, from.row) + tile / 2f).toPx()
                            val x2 = xOf(to.col).toPx(); val y2 = (yOf(pt.sec, to.row) + tile / 2f).toPx()
                            val pts = if (from.row == to.row) listOf(androidx.compose.ui.geometry.Offset(x0, y0), androidx.compose.ui.geometry.Offset(x2, y2))
                            else listOf(androidx.compose.ui.geometry.Offset(x0, y0), androidx.compose.ui.geometry.Offset(minOf(x0 + (tile * (COL_STEP - 1f)).toPx(), x2), y2), androidx.compose.ui.geometry.Offset(x2, y2))
                            val lens = pts.zipWithNext { a, b -> (b - a).getDistance() }
                            var left = lens.sum() * p
                            for (k in lens.indices) {
                                if (left <= 0f) break
                                val take = minOf(left, lens[k]); val f = if (lens[k] > 0f) take / lens[k] else 0f
                                drawLine(Color.White, pts[k], pts[k] + (pts[k + 1] - pts[k]) * f, strokeWidth = stroke, cap = androidx.compose.ui.graphics.StrokeCap.Round)
                                left -= take
                            }
                        }
                    }
                }
                places.forEachIndexed { i, pl ->
                    val n = pl.node
                    val here = found[i]
                    val isSel = i == selected
                    val sc by androidx.compose.animation.core.animateFloatAsState(if (i == grown) 1.5f else 1f, androidx.compose.animation.core.tween(170), label = "grow")
                    Box(Modifier.offset(xOf(n.col), yOf(pl.sec, n.row)).size(tile).zIndex(if (isSel) 5f else 0f).graphicsLayer { scaleX = sc; scaleY = sc }) {
                        if (here.isEmpty()) {
                            val shape = RoundedCornerShape(COVER_RADIUS)
                            Box(Modifier.fillMaxSize().clip(shape).background(Color(0xFF15151A)).border(androidx.compose.foundation.BorderStroke(1.dp, Color(0xFF2A2A31)), shape))
                        } else {
                            var shown by remember(here) { mutableStateOf(here.indexOfFirst { it.id == lastTimelineGame }.coerceAtLeast(0)) }
                            val g = here[shown]
                            fun artOf(x: GameEntity) = BoxArt.loadCleanSquare(ctx, x) ?: BoxArt.loadSquare(ctx, x) ?: BoxArt.load(ctx, x)
                            // The focused game glows like magical healing energy: a steady soft glow, with small flecks of colour drifting up through it
                            val art = remember(g.id, tick) { artOf(g) }
                            // The highlighted game counts as selected (its colours are the coverglow) before it has taken the focus.
                            if (isSel) LaunchedEffect(g.id) { onFocused(g) }
                            // The halo (glow and rays) comes and goes with the tile's growing and shrinking: from nothing to full over the same time.
                            val halo by androidx.compose.animation.core.animateFloatAsState(if (isSel && i == grown) 1f else 0f, androidx.compose.animation.core.tween(170), label = "halo")
                            val haloColors = remember(art) { edgeColors(art) }
                            if (halo > 0.01f) HealingGlow(halo, haloColors)
                            // A stack: the next game peeks out behind the front one, two dots show which of them is in front; up / down flips
                            if (here.size > 1) {
                                val back = here[(shown + 1) % here.size]
                                val backArt = remember(back.id, tick) { artOf(back) }
                                if (backArt != null) Image(backArt, null, Modifier.fillMaxSize().offset(10.dp, (-10).dp).clip(RoundedCornerShape(COVER_RADIUS)).graphicsLayer { alpha = 0.55f }, contentScale = ContentScale.Fit)
                            }
                            val flip = Modifier.onPreviewKeyEvent { e ->
                                if (here.size > 1 && (e.key == Key.DirectionUp || e.key == Key.DirectionDown)) {
                                    if (e.type == KeyEventType.KeyDown) {
                                        val next = shown + if (e.key == Key.DirectionDown) 1 else -1
                                        if (next in here.indices) { shown = next; lastTimelineGame = here[shown].id; onFocused(here[shown]) } else hop(e.key == Key.DirectionDown)      // past the last / first game: on to the next timeline
                                    }
                                    true
                                } else false
                            }
                            val layers = remember(g.id, tick) { BoxArt.loadDepth(ctx, g) }      // the layered, zoomed covers
                            CoverTile(g, art, flip.focusRequester(tileFocus.getOrPut(here[0].id) { FocusRequester() }), {
                                if (i == selected || i == wanted[0]) { wanted[0] = -1; selected = i; lastTimelineGame = g.id; onFocused(g) }
                                else { focusPlace(selected); wanted[0] = -1; recentre++ }
                            }, { wanted[0] = -1; selected = i; lastTimelineGame = g.id; onOpen(g) }, layers, tilt, focusBorder = false, big = i == grown)
                            if (here.size > 1) Column(Modifier.align(Alignment.CenterEnd).padding(end = 5.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                                here.indices.forEach { d -> Box(Modifier.size(7.dp).clip(androidx.compose.foundation.shape.CircleShape).background(if (d == shown) Color.White else Color.White.copy(alpha = 0.35f))) }
                            }
                        }
                    }
                }
            }
        }
    }
}

private const val DEPTH_BACK_SCALE = 1.50f     // the art layer is drawn this much larger than its tile (25 % spare edge on each side)
private const val DEPTH_BACK_SHIFT = 0.15f     // how far the art layer slides at full tilt, as a fraction of the tile (must stay under the 25 % spare edge)


/** True in the Depth effect's "unselected" mode: the selected (focused) game shows its normal static card, the others float. */
private val LocalDepthIdleOnly = androidx.compose.runtime.staticCompositionLocalOf { false }

/** The covers on screen by game id, filled by [CoverTile]: the START / RESUME buttons are placed over the opened one. */
private val LocalTileCoords = androidx.compose.runtime.staticCompositionLocalOf<HashMap<Long, LayoutCoordinates>?> { null }

/** One cover (a square). Controller focus shows as the cover glow; A / tap opens the game's launch sheet. No art: the game's name on the tile. */
@Composable
private fun CoverTile(g: GameEntity, art: ImageBitmap?, modifier: Modifier, onFocused: () -> Unit, onOpen: () -> Unit, layers: Pair<ImageBitmap, ImageBitmap>? = null, tilt: State<androidx.compose.ui.geometry.Offset>? = null, focusBorder: Boolean = true, big: Boolean? = null) {
    val src = remember { androidx.compose.foundation.interaction.MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    LaunchedEffect(focused) { if (focused) onFocused() }
    val shape = RoundedCornerShape(COVER_RADIUS)
    val tileCoords = LocalTileCoords.current
    Box(
        modifier.onGloballyPositioned { tileCoords?.put(g.id, it) }.fillMaxWidth().aspectRatio(1f).coverGlow(focused && focusBorder, radius = COVER_RADIUS).clip(shape).background(if (art == null && layers == null) Color(0xFF212121) else Color.Transparent)     // no dark plate under art: it showed as a line at the edge
            .onPreviewKeyEvent { e -> if (e.key == Key.ButtonA) { if (e.type == KeyEventType.KeyUp) onOpen(); true } else false }
            .clickable(interactionSource = src, indication = null, onClick = onOpen),
        contentAlignment = Alignment.Center,
    ) {
        if (layers != null && tilt != null) {
            // OFF mode: the selected game's art eases from the zoomed look to its flat card, at the same pace as the tile grows.
            val still = (big ?: focused) && LocalDepthIdleOnly.current
            val zoom by androidx.compose.animation.core.animateFloatAsState(if (still) 1f else DEPTH_BACK_SCALE, androidx.compose.animation.core.tween(170), label = "artZoom")
            // The art sits behind the screen (drawn 8% larger so its edge never shows) and slides against the tilt; the logo layer stays fixed on the tile.
            Image(layers.first, g.title, Modifier.fillMaxSize().graphicsLayer {
                scaleX = zoom; scaleY = zoom
                translationX = -tilt.value.x * size.width * DEPTH_BACK_SHIFT; translationY = -tilt.value.y * size.height * DEPTH_BACK_SHIFT
            }, contentScale = ContentScale.Fit)
            Image(layers.second, null, Modifier.fillMaxSize(), contentScale = ContentScale.Fit)
        } else
        if (art != null) Image(art, g.title, Modifier.fillMaxSize(), contentScale = ContentScale.Fit)
        else Text(g.title, Modifier.padding(6.dp), style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurface, textAlign = TextAlign.Center, maxLines = 6)
    }
}

/** PlayStation 2 face-button colours for the key hints: A = red, B = blue, X = green, Y = pink (swapped from the PS2 colours). */
private val HINT_COLORS = mapOf(
    'A' to androidx.compose.ui.graphics.Color(0xFFE5566D), 'B' to androidx.compose.ui.graphics.Color(0xFF6C8FE0),
    'X' to androidx.compose.ui.graphics.Color(0xFF3FC9A0), 'Y' to androidx.compose.ui.graphics.Color(0xFFE08FC2),
)

/** Colours the button letters of a hint like "A SELECT    X OPTIONS" (a single letter standing alone as a word). */
private fun coloredKeyHint(hint: String): androidx.compose.ui.text.AnnotatedString = androidx.compose.ui.text.buildAnnotatedString {
    append(hint)
    Regex("(?<![A-Z])[ABXY](?![A-Z])").findAll(hint).forEach { m ->
        HINT_COLORS[m.value[0]]?.let { addStyle(androidx.compose.ui.text.SpanStyle(color = it), m.range.first, m.range.last + 1) }
    }
}

/** True while Nebulos is the device's chosen home app; re-read on every resume (the choice is made in a system screen). */
@Composable
private fun rememberIsHomeApp(): androidx.compose.runtime.State<Boolean> {
    val ctx = LocalContext.current
    val st = remember { mutableStateOf(isHomeApp(ctx)) }
    val owner = androidx.lifecycle.compose.LocalLifecycleOwner.current
    DisposableEffect(owner) {
        val ob = androidx.lifecycle.LifecycleEventObserver { _, e -> if (e == androidx.lifecycle.Lifecycle.Event.ON_RESUME) st.value = isHomeApp(ctx) }
        owner.lifecycle.addObserver(ob); onDispose { owner.lifecycle.removeObserver(ob) }
    }
    return st
}

private fun isHomeApp(ctx: android.content.Context): Boolean {
    val home = android.content.Intent(android.content.Intent.ACTION_MAIN).addCategory(android.content.Intent.CATEGORY_HOME)
    return ctx.packageManager.resolveActivity(home, android.content.pm.PackageManager.MATCH_DEFAULT_ONLY)?.activityInfo?.packageName == ctx.packageName
}

private fun openHomeAppSettings(ctx: android.content.Context) {
    runCatching { ctx.startActivity(android.content.Intent(android.provider.Settings.ACTION_HOME_SETTINGS)) }
        .onFailure { runCatching { ctx.startActivity(android.content.Intent(android.provider.Settings.ACTION_MANAGE_DEFAULT_APPS_SETTINGS)) } }
}

@Composable
private fun SettingsTab(vm: MainViewModel, pickSave: () -> Unit) {
    val ctx = LocalContext.current
    val saveInfo by vm.saveInfo.collectAsStateWithLifecycle()
    val saveStatus by vm.saveStatus.collectAsStateWithLifecycle()
    val saveWarning by vm.saveWarning.collectAsStateWithLifecycle()
    val saveOthers by vm.saveOthers.collectAsStateWithLifecycle()
    val tick by vm.prefsTick.collectAsStateWithLifecycle()
    var open by remember { mutableStateOf<String?>(null) }
    fun toggle(k: String) { open = if (open == k) null else k }
    val apps = remember { launchableApps(ctx) }   // re-read each time Settings opens
    var owner by remember { mutableStateOf(com.noryan.nebulos.system.Kiosk.isOwner(ctx)) }   // kiosk mode hides Android's own settings, so some are here
    val row = Modifier.heightIn(min = SettingRowHeight)     // every row is as tall as a switch row, so they are evenly spaced
    // Updates: Accreator leaves the newer app on the device. Opening Settings asks about it every time; the version number checks on demand.
    var prompt by remember { mutableStateOf<UpdatePrompt?>(null) }
    LaunchedEffect(Unit) { com.noryan.nebulos.system.SelfUpdate.pending(ctx)?.let { prompt = UpdatePrompt(it) } }
    val versionFocus = remember { FocusRequester() }
    var askedByTap by remember { mutableStateOf(false) }
    // The D-pad's top and bottom: Settings opens with the focus on an unseen spot above the first row, so the first Down lands on it (Brightness);
    // Down from the version number at the bottom goes round to it again.
    val top = remember { FocusRequester() }
    var atTop by remember { mutableStateOf(false) }
    var onFirst by remember { mutableStateOf(false) }
    var atBottom by remember { mutableStateOf(false) }
    val list = androidx.compose.foundation.lazy.rememberLazyListState()
    val focusManager = androidx.compose.ui.platform.LocalFocusManager.current
    val scope = androidx.compose.runtime.rememberCoroutineScope()
    LaunchedEffect(Unit) { kotlinx.coroutines.delay(80); if (prompt == null) runCatching { top.requestFocus() } }
    // A plain list: each setting's name on the left, its value on the right. A row that is open folds its options down under it, indented.
    Box(Modifier.fillMaxSize()) {
    Column(Modifier.fillMaxSize().onPreviewKeyEvent { e ->
        when {
            e.key == Key.DirectionDown && atBottom -> {
                if (e.type == KeyEventType.KeyDown) scope.launch { list.scrollToItem(0); runCatching { top.requestFocus() }; focusManager.moveFocus(androidx.compose.ui.focus.FocusDirection.Down) }
                true
            }
            e.key == Key.DirectionUp && (onFirst || atTop) -> true   // nothing above the first row
            else -> false
        }
    }) {
    Box(Modifier.fillMaxWidth().height(1.dp).focusRequester(top).onFocusChanged { atTop = it.isFocused }.focusable())
    LazyColumn(Modifier.weight(1f).fillMaxWidth(), state = list, contentPadding = PaddingValues(vertical = 2.dp)) {
        item { if (owner) Box(Modifier.onFocusChanged { onFirst = it.hasFocus }) { BrightnessRow() } }
        item { if (owner) RefreshRateRow() }
        item {
            if (!com.noryan.nebulos.system.Kiosk.inLockTask(ctx)) Box(Modifier.padding(horizontal = 16.dp, vertical = 4.dp)) { AppIconRow(apps) { launchApp(ctx, it) } }
        }
        item {
            var sounds by remember { mutableStateOf(com.noryan.nebulos.system.Sfx.enabled) }
            SegmentedRow("MENU SOUNDS", listOf("OFF", "ON"), if (sounds) 1 else 0) { sounds = it == 1; com.noryan.nebulos.system.Sfx.setEnabled(ctx, sounds) }
        }
        item {
            val isHome by rememberIsHomeApp()
            // (Android decides the home app: either choice opens its home-app screen, where it is changed)
            SegmentedRow("NEBULOS SET AS HOME LAUNCHER", listOf("OFF", "ON"), if (isHome) 1 else 0) { if ((it == 1) != isHome) openHomeAppSettings(ctx) }
        }
        item { Column { KioskSettings { owner = com.noryan.nebulos.system.Kiosk.isOwner(ctx) } } }
        item {
            val saveName = if (saveWarning != null) "APP STORAGE (WARNING)" else saveInfo?.path?.let(::friendlyPath) ?: "NOT SET UP YET"
            SettingRow("SAVE DATA FOLDER", saveName, open == "save", { toggle("save") }, modifier = row) {
                if (saveWarning != null) Note("WARNING: $saveWarning")
                saveInfo?.let { i -> Note("${i.dataFiles}${if (i.capped) "+" else ""} save files, ${com.noryan.nebulos.api.save.SaveRoot.sizeLabel(i.bytes)}, last changed ${saveDate(i.lastModified)}") }
                FocusLine("SEARCH AGAIN", right = "AUTO-FIND") { vm.searchSaveAgain() }
                FocusLine("PICK FOLDER...") { pickSave() }
                if (saveStatus.isNotEmpty()) Note("STATUS: $saveStatus")
                saveOthers.forEach { o -> FocusLine("USE ${o.path}", right = com.noryan.nebulos.api.save.SaveRoot.sizeLabel(o.bytes)) { vm.chooseSave(o.path) } }
                Note("All game saves and save states of every emulator live in this one folder (named ${com.noryan.nebulos.api.save.SaveRoot.FOLDER_NAME}). Copy it to another device's ROMs folder and Nebulos finds it by itself. Shader caches, configs, keys and BIOS are not stored there.")
            }
        }
        if (saveWarning != null && open != "save") item { Note("WARNING: $saveWarning") }
        item { if (owner) AndroidSettingsRow(row) }
    }
    VersionFooter(Modifier.focusRequester(versionFocus).onFocusChanged { atBottom = it.isFocused }) {
        askedByTap = true
        prompt = UpdatePrompt(com.noryan.nebulos.system.SelfUpdate.pending(ctx))
    }
    }
    prompt?.let { p ->
        UpdateDialog(p, onInstall = { prompt = p.copy(message = com.noryan.nebulos.system.SelfUpdate.install(ctx) ?: "INSTALLING ... NEBULOS RESTARTS WHEN DONE") }) {
            prompt = null
        }
    }
    }
    LaunchedEffect(prompt == null) { if (prompt == null && askedByTap) { askedByTap = false; runCatching { versionFocus.requestFocus() } } }
}

/** What the update window shows: the newer app waiting (null = this is the newest), and what became of installing it. */
private data class UpdatePrompt(val pending: com.noryan.nebulos.system.SelfUpdate.Pending?, val message: String? = null)

/** The version under the settings; tapping it (or A) checks for an update. */
@Composable
private fun VersionFooter(modifier: Modifier, onCheck: () -> Unit) {
    val src = remember { androidx.compose.foundation.interaction.MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    Column(Modifier.fillMaxWidth().padding(horizontal = 16.dp, vertical = 4.dp), horizontalAlignment = Alignment.CenterHorizontally) {
        Text("Nebulos ${BuildConfig.VERSION_NAME}", modifier.coverGlow(focused, reach = 8.dp).clip(RoundedCornerShape(8.dp))
            .clickable(interactionSource = src, indication = null, onClick = onCheck).padding(horizontal = 16.dp, vertical = 6.dp),
            style = MaterialTheme.typography.labelMedium, color = if (focused) Color.White else MaterialTheme.colorScheme.onSurfaceVariant)
        Text("GPLv3. Embedded emulator cores keep their own licenses.", style = MaterialTheme.typography.labelSmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant, textAlign = TextAlign.Center)
    }
}

/** A window over Settings; the controller stays on its buttons until it is closed (B, Back or a tap outside). */
@OptIn(androidx.compose.ui.ExperimentalComposeUiApi::class)
@Composable
private fun UpdateDialog(p: UpdatePrompt, onInstall: () -> Unit, onClose: () -> Unit) {
    val focus = remember { FocusRequester() }
    val input = androidx.compose.ui.platform.LocalInputModeManager.current
    val offer = p.pending != null && p.message == null
    BackHandler { onClose() }
    LaunchedEffect(offer) { kotlinx.coroutines.delay(80); runCatching { input.requestInputMode(androidx.compose.ui.input.InputMode.Keyboard); focus.requestFocus() } }
    val shape = RoundedCornerShape(12.dp)
    Box(Modifier.fillMaxSize().background(Color(0xCC000000)).pointerInput(Unit) { detectTapGestures { onClose() } }, contentAlignment = Alignment.Center) {
        Column(Modifier.widthIn(max = 420.dp).fillMaxWidth(0.8f).clip(shape).background(Color.Black)
            .border(androidx.compose.foundation.BorderStroke(2.dp, Color(0xFF2A2A31)), shape)
            .focusProperties { exit = { FocusRequester.Cancel } }.focusGroup()
            .pointerInput(Unit) { detectTapGestures { } }.padding(20.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp), horizontalAlignment = Alignment.CenterHorizontally) {
            Text(if (p.pending != null) "UPDATE AVAILABLE" else "UP TO DATE", style = MaterialTheme.typography.titleMedium, color = Color.White)
            Text(p.message ?: p.pending?.let { "Version ${it.versionName}, ${it.bytes / 1_000_000} MB. Updating restarts Nebulos; games, saves and settings stay." }
                ?: "No newer version is on this device. Send one from Accreator.",
                style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.onSurfaceVariant, textAlign = TextAlign.Center)
            if (offer) {
                CoverButton("UPDATE", Modifier.focusRequester(focus), onInstall)
                CoverButton("LATER", Modifier, onClose)
            } else CoverButton("OK", Modifier.focusRequester(focus), onClose)
        }
    }
}

/** The height of one Settings row. */
internal val SettingRowHeight = 39.dp

/**
 * One Settings row. Closed: a menu-style button (name, with [value] under it). Open: the same button becomes the header of a single
 * bordered box that holds [children] (options drawn as flat small buttons, notes as centered text).
 */
@Composable
internal fun SettingRow(label: String, value: String?, expanded: Boolean, onToggle: () -> Unit, dim: Boolean = false, modifier: Modifier = Modifier, children: @Composable () -> Unit) {
    FocusLine(label, modifier, right = value, marked = expanded, dim = dim, onAlt = onToggle, onClick = onToggle)
    if (expanded) CompositionLocalProvider(LocalListIndent provides 28.dp) { Column { children() } }
}

private class LaunchableApp(val label: String, val component: android.content.ComponentName, val icon: android.graphics.drawable.Drawable)

/** The device's apps as a row of icons (scrolls sideways); controller focus shows as the cover glow. */
@Composable
private fun AppIconRow(apps: List<LaunchableApp>, onLaunch: (LaunchableApp) -> Unit) {
    if (apps.isEmpty()) return
    val shape = androidx.compose.foundation.shape.RoundedCornerShape(10.dp)
    androidx.compose.foundation.lazy.LazyRow(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(10.dp), contentPadding = PaddingValues(vertical = 4.dp)) {
        items(apps, key = { it.component.flattenToString() }) { a ->
            val src = remember { androidx.compose.foundation.interaction.MutableInteractionSource() }
            val focused by src.collectIsFocusedAsState()
            val bitmap = remember(a) { a.icon.toBitmap(128, 128).asImageBitmap() }
            Image(bitmap, a.label, Modifier.size(56.dp).clip(shape)
                .border(androidx.compose.foundation.BorderStroke(2.dp, if (focused) Color.Transparent else androidx.compose.ui.graphics.Color(0xFF2A2A31)), shape)
                .clickable(interactionSource = src, indication = null) { onLaunch(a) }.padding(4.dp))
        }
    }
}

/** Launcher-visible apps other than Nebulos, A-Z. Needs the LAUNCHER <queries> entry in the manifest (Android 11+ package visibility). */
private fun launchableApps(ctx: android.content.Context): List<LaunchableApp> {
    val pm = ctx.packageManager
    val main = android.content.Intent(android.content.Intent.ACTION_MAIN).addCategory(android.content.Intent.CATEGORY_LAUNCHER)
    return pm.queryIntentActivities(main, 0)
        .filter { it.activityInfo.packageName != ctx.packageName }
        .map { LaunchableApp(it.loadLabel(pm).toString(), android.content.ComponentName(it.activityInfo.packageName, it.activityInfo.name), it.loadIcon(pm)) }
        .sortedBy { it.label.lowercase() }
}

private fun launchApp(ctx: android.content.Context, a: LaunchableApp) {
    runCatching {
        ctx.startActivity(android.content.Intent(android.content.Intent.ACTION_MAIN).addCategory(android.content.Intent.CATEGORY_LAUNCHER)
            .setComponent(a.component).addFlags(android.content.Intent.FLAG_ACTIVITY_NEW_TASK or android.content.Intent.FLAG_ACTIVITY_RESET_TASK_IF_NEEDED))
    }
}

@Composable
internal fun Section(t: String) {
    Text(t, Modifier.padding(start = 16.dp, top = 14.dp, bottom = 2.dp),
        style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.primary)
}

@Composable
internal fun Note(t: String) {
    Text(t, Modifier.padding(start = 16.dp + LocalListIndent.current, end = 16.dp, top = 2.dp, bottom = 6.dp),
        style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
}

/**
 * A folder path for people: `/storage/emulated/0/_ROMS` -> `_ROMS` (the internal storage is the default place, so it is not named), `/storage/6ADF-AE4E/_ROMS/x` -> `SD Card/_ROMS/x`.
 * Every folder of the real path is kept; only the volume part is renamed or left out. Anything else keeps its own path, split the same way.
 */
internal fun friendlyPath(path: String): String {
    val parts = path.trim('/').split('/').filter { it.isNotEmpty() }
    if (parts.firstOrNull() == "storage" && parts.size >= 2) {
        return if (parts[1] == "emulated") parts.drop(3).joinToString("/").ifEmpty { "Internal Storage" }
        else (listOf("SD Card") + parts.drop(2)).joinToString("/")
    }
    if (parts.firstOrNull() == "sdcard") return parts.drop(1).joinToString("/").ifEmpty { "Internal Storage" }
    return parts.joinToString("/").ifEmpty { "/" }
}
