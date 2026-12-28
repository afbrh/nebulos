package com.noryan.nebulos.ui

import com.noryan.nebulos.shared.*

import com.noryan.nebulos.api.ui.CoverGlow
import com.noryan.nebulos.api.ui.set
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
import androidx.compose.foundation.gestures.detectTapGestures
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
    // The Nova's stick lights follow the cover glow (5 % brightness), unless Settings turned them off.
    val glowNow = com.noryan.nebulos.api.ui.CoverGlow.colors
    val ledsOn = com.noryan.nebulos.system.StickLeds.enabled
    // When the selection changes the lights glide from the old colour to the new one.
    val ledFade = remember { arrayOf<Color?>(null, null) }      // [colour the glide started from, colour it ends on]
    val ledFadeStart = remember { longArrayOf(0L) }
    LaunchedEffect(glowNow, ledsOn) {
        kotlinx.coroutines.withContext(kotlinx.coroutines.Dispatchers.IO) {
            // Written when the value changes, and again every 2 seconds: Android's own charging light writes to the same LEDs and would otherwise win.
            var last = ""; var lastAt = 0L
            while (true) {
                val now = android.os.SystemClock.elapsedRealtime()
                val target = com.noryan.nebulos.system.StickLeds.colourOf(glowNow)
                val p = if (ledFadeStart[0] == 0L) 1f else ((now - ledFadeStart[0]) / GROW_MS.toFloat()).coerceIn(0f, 1f)
                val cur = ledFade[1]?.let { to -> androidx.compose.ui.graphics.lerp(ledFade[0] ?: to, to, FLOAT_EASING.transform(p)) }
                val c = if (!ledsOn) null else if (cur == null || ledFade[1] == target) cur ?: target else {
                    // the target changed: start a new glide from where the lights are now
                    ledFade[0] = cur; ledFade[1] = target; ledFadeStart[0] = now; cur
                }
                if (ledsOn && ledFade[1] == null) { ledFade[0] = target; ledFade[1] = target }
                val v = com.noryan.nebulos.system.StickLeds.valueOf(c, 1f)
                if (v != last || now - lastAt > 2000) { com.noryan.nebulos.system.StickLeds.show(c); last = v; lastAt = now }
                kotlinx.coroutines.delay(33)
            }
        }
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
    val starTick by vm.prefsTick.collectAsStateWithLifecycle()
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
    // Closing Settings leaves the home screen as it was: the timeline takes its focus back by itself (the selected game); a tab only gets it when there is no timeline.
    LaunchedEffect(closedSettings) { if (closedSettings) { closedSettings = false; if (gameCount.isEmpty()) runCatching { focusOf(tab).requestFocus() } } }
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
    // Settings (and the editors) float over the same star sky as the home screen.
    if (!timelineShowing) run { val sctx = LocalContext.current; val sArt = remember(gameCount) { AndroidShelfArt(sctx, gameCount) }; SpaceBackdrop(starScroll, 64.dp, remember(gameCount) { gameCount.map { it.shelf() } }, starTick, sArt) }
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
    val specs = remember(games, tick) { TIMELINE_SPECS.filter { sp -> games.any { sp.owns(it.title) } }.ifEmpty { listOf(ZELDA_TIMELINE) } }
    val depthMode = vm.depthMode.collectAsStateWithLifecycle().value
    val tileFocus = remember { HashMap<Long, FocusRequester>() }
    var lastTile by remember { mutableStateOf<Long?>(null) }
    // Every selection on every screen glows in the colours of the last selected game's cover.
    LaunchedEffect(lastTile, tick, games) {
        val g = games.firstOrNull { it.id == lastTile } ?: return@LaunchedEffect
        CoverGlow.set(ctx, edgeColors(AndroidShelfArt(ctx, listOf(g)).cover(g.shelf())))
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
                    val shelfArt = remember(games) { AndroidShelfArt(ctx, games) }
                    val shelfGames = remember(games) { games.map { it.shelf() } }
                    val byId = remember(games) { games.associateBy { it.id } }
                    androidx.compose.runtime.CompositionLocalProvider(LocalJakMark provides { Image(painterResource(R.drawable.jak_j), null, Modifier.size(width = 36.dp, height = 28.dp)) }) {
                        TimelineView(specs, shelfGames, tick, shelfArt, tileFocus, onFocused = { lastTile = it.id }, onOpen = { byId[it.id]?.let(::openGame) })
                    }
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
    // A plain list: each setting's name on the left, its value on the right. A row that is open folds its options down under it, indented.
    Box(Modifier.fillMaxSize()) {
    SettingsFrame(BuildConfig.VERSION_NAME, { LogoMark(64) }, versionFocus, onVersion = {
        askedByTap = true
        prompt = UpdatePrompt(com.noryan.nebulos.system.SelfUpdate.pending(ctx))
    }) { firstRow ->
        item { if (owner) Box(firstRow) { BrightnessRow() } }
        item { if (owner) RefreshRateRow() }
        item {
            if (!com.noryan.nebulos.system.Kiosk.inLockTask(ctx)) Box(Modifier.padding(horizontal = 16.dp, vertical = 4.dp)) { AppIconRow(apps) { launchApp(ctx, it) } }
        }
        item {
            var sounds by remember { mutableStateOf(com.noryan.nebulos.system.Sfx.enabled) }
            SegmentedRow("MENU SOUNDS", listOf("OFF", "ON"), if (sounds) 1 else 0) { sounds = it == 1; com.noryan.nebulos.system.Sfx.setEnabled(ctx, sounds) }
        }
        item {
            SegmentedRow("STICK LEDS", listOf("OFF", "ON"), if (com.noryan.nebulos.system.StickLeds.enabled) 1 else 0) { com.noryan.nebulos.system.StickLeds.setEnabled(ctx, it == 1) }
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
                CoverButton("UPDATE", Modifier.focusRequester(focus), onClick = onInstall)
                CoverButton("LATER", Modifier, onClick = onClose)
            } else CoverButton("OK", Modifier.focusRequester(focus), onClick = onClose)
        }
    }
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





/** The home screen's pictures on Android: the box-art folders, by game. */
class AndroidShelfArt(private val ctx: android.content.Context, games: List<GameEntity>) : ShelfArt {
    private val byId = games.associateBy { it.id }
    override fun cover(g: ShelfGame): ImageBitmap? = byId[g.id]?.let { BoxArt.loadCleanSquare(ctx, it) ?: BoxArt.loadSquare(ctx, it) ?: BoxArt.load(ctx, it) }
    override fun depth(g: ShelfGame): Pair<ImageBitmap, ImageBitmap>? = byId[g.id]?.let { BoxArt.loadDepth(ctx, it) }
}

fun GameEntity.shelf() = ShelfGame(id, title, fileName, system)
