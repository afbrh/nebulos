package com.noryan.nebulos.ui

import android.content.Intent
import android.net.Uri
import android.os.Environment
import android.provider.Settings
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.Image
import androidx.compose.ui.draw.clip
import androidx.compose.ui.layout.layout
import androidx.compose.ui.layout.positionInParent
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
    Column(
        Modifier.fillMaxSize().onPreviewKeyEvent { e ->
            focusSeen.value = true
            false
        }
    ) {
        InfoBar(vm)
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
                    settingsOpen -> SettingsTab(vm, pickSave)
                    tab == CollectionRules.GAMES_TAB -> GameList(vm, null)
                    else -> GameList(vm, tab)
                }
            }
        }
        tabOpts?.let { o -> cols.firstOrNull { it.id == o.id }?.let { c -> CollectionOptions(vm, c, o.mode, { tabOpts = o.copy(mode = it) }, { tabOpts = null }) } }
        // Bottom bar: [GAMES] [+] and the collection tabs (they scroll when there are many; focus
        // scrolls them into view). Visual order matches the L1/R1 cycle. B (Back) opens Settings, X and Y do nothing on a tab; a long press on a collection
        // tab (touch) still opens that collection's own options.
        val newOpen = editor != null && editor?.collectionId == null
        val showSel = !settingsOpen && !newOpen
        if (cols.isNotEmpty() || scanning) Row(Modifier.fillMaxWidth().padding(horizontal = 16.dp, vertical = 6.dp).onFocusChanged { tabsFocused = it.hasFocus }, verticalAlignment = Alignment.CenterVertically) {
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
        }

    }
}

/** One line of the game list; [grouped] = it sits in a series tab, so the series part of its title is dropped. */
private data class ListRow(val g: com.noryan.nebulos.data.GameEntity, val grouped: Boolean)

/** A category tab across the top of the game list and the games under it. */
private class Category(val name: String, val rows: List<ListRow>) {
    /** Tab text: "The Legend of Zelda" -> "Zelda", "Super Mario" -> "Mario". */
    val label: String get() = name.removePrefix("The Legend of ").removePrefix("Super ")
}

/** Series that fold into one heading in the list: title prefix -> heading. A series with a single game stays a plain line. */
private val SERIES = listOf("metroid prime" to "Metroid Prime", "metroid - prime" to "Metroid Prime", "metroid" to "Metroid",   // (the first prefix that fits wins)
    "the legend of zelda" to "The Legend of Zelda", "super mario" to "Super Mario",
    "sly " to "Sly Cooper", "jak " to "Jak and Daxter", "ratchet " to "Ratchet & Clank",
    "pokemon" to "Pokemon", "pokémon" to "Pokemon", "dark cloud" to "Dark Cloud", "god of war" to "God of War")

/** A game's line inside its series heading: the series part before " - " is dropped ("The Legend of Zelda - A Link to the Past" -> "A Link to the Past"). */
internal fun titleInSeries(title: String): String =
    if (title.startsWith("super mario land", ignoreCase = true) || title.startsWith("super mario world 2", ignoreCase = true) || title.startsWith("metroid prime", ignoreCase = true)) title   // Land, Yoshi's Island and the Primes keep their whole name
    else if (seriesOf(title) != null && " - " in title) title.substringAfter(" - ").trim().ifEmpty { title } else title

/** Every PlayStation 2 game folds into this one heading, whatever its series. */
private const val PS2_HEADING = "PS2"

/** Sly, Jak and Ratchet keep their own heading even though they are PS2 games; every other PS2 game folds into [PS2_HEADING]. */
private val PS2_SERIES = setOf("Sly Cooper", "Jak and Daxter", "Ratchet & Clank")

private fun headingOf(g: com.noryan.nebulos.data.GameEntity): String? =
    if (g.system == "PS2") seriesOf(g.title)?.takeIf { it in PS2_SERIES } ?: PS2_HEADING else seriesOf(g.title)

/** The label shown above a collection in the Art grid (PS2 and the single games have none). */
private val COLLECTION_LABELS = mapOf("The Legend of Zelda" to "The Legend of Zelda", "Metroid" to "Metroid", "Metroid Prime" to "Metroid Prime", "Super Mario" to "Super Mario",
    "Pokemon" to "Pokémon", "Jak and Daxter" to "Jak and Daxter", "Ratchet & Clank" to "Ratchet & Clank", "Sly Cooper" to "Sly Cooper")

/** A collection's tab text in the HUD bar: "The Legend of Zelda" -> "ZELDA", "Super Mario" -> "MARIO"; games outside any series -> "OTHER". */
private fun artLabel(key: String): String = if (key.startsWith("\u0000")) "OTHER" else key.removePrefix("The Legend of ").removePrefix("Super ").uppercase()

/** The collection a game belongs to in the Art grid: its series (PS2 games share one), else "other". */
private fun collectionOf(g: com.noryan.nebulos.data.GameEntity): String = headingOf(g) ?: "\u0000other"

/** The group of collections a game sits in: Metroid and Metroid Prime are one group; every other collection is its own; all the rest together. */
private fun groupOf(g: com.noryan.nebulos.data.GameEntity): String = collectionOf(g).let { if (it == "Metroid Prime") "Metroid" else it }

internal fun seriesOf(title: String): String? = SERIES.firstOrNull { title.startsWith(it.first, ignoreCase = true) }?.second

private val OTHER_M = Regex("^metroid\\W*other\\W*m\\b", RegexOption.IGNORE_CASE)

/** Where a title's series sits in the flat list: A-Z by series, (Other M sorts last inside Metroid, see categoriesOf). */
internal fun listPlace(title: String): String = (seriesOf(title) ?: title).lowercase()

/** Collections in order of importance; every other game comes after them. */
private val PINNED_SERIES = listOf("The Legend of Zelda", "Metroid", "Metroid Prime", "Super Mario", "Pokemon", "Jak and Daxter", "Ratchet & Clank", "Sly Cooper", PS2_HEADING)

/** The whole library as one raw list (no tabs): the collections in [PINNED_SERIES] order, then the rest (A-Z); each collection in release order. Full titles. */
private fun categoriesOf(games: List<com.noryan.nebulos.data.GameEntity>): List<Category> {
    fun rank(g: com.noryan.nebulos.data.GameEntity) = PINNED_SERIES.indexOf(headingOf(g)).let { if (it < 0) PINNED_SERIES.size else it }
    val sorted = games.sortedWith(
        compareBy<com.noryan.nebulos.data.GameEntity> { rank(it) }.thenBy { listPlace(it.title) }
            .thenBy { if (OTHER_M.containsMatchIn(it.title)) 1 else 0 }      // Other M: below the other Metroid games
            .thenBy { g -> seriesOf(g.title)?.let { ReleaseOrder.rank(it, g.title) } ?: 0 }
            .thenBy { it.title.lowercase() }
            .thenBy { if (it.system == "WIIU" || it.system == "SWITCH2") 1 else 0 })
    return listOf(Category("All Games", sorted.map { ListRow(it, false) }))
}

/** The game list: the whole library ([collectionId] == null) or one collection's games. Same rows; A / tap opens the launch panel. */
@OptIn(androidx.compose.material3.ExperimentalMaterial3Api::class, androidx.compose.ui.ExperimentalComposeUiApi::class)
@Composable
private fun GameList(vm: MainViewModel, collectionId: Long?) {
    val catStep by vm.catStep.collectAsStateWithLifecycle()
    val ctx = LocalContext.current
    val all by vm.games.collectAsStateWithLifecycle()
    val members by vm.members.collectAsStateWithLifecycle()
    val collections by vm.collections.collectAsStateWithLifecycle()
    val tick by vm.prefsTick.collectAsStateWithLifecycle()
    val scanning by vm.scanning.collectAsStateWithLifecycle()
    val launching by vm.launching.collectAsStateWithLifecycle()
    var expanded by remember(collectionId) { mutableStateOf<Long?>(null) }
    val optFocus = remember { androidx.compose.ui.focus.FocusRequester() }
    LaunchedEffect(expanded) { if (expanded != null) runCatching { optFocus.requestFocus() } }
    var addOpen by remember(collectionId) { mutableStateOf<Long?>(null) }
    var coreOpen by remember(collectionId) { mutableStateOf<Long?>(null) }
    // A / tap on a game opens its launch panel (RESUME GAME when it has a save state, START GAME, GAME OPTIONS) instead of launching at once.
    var launchFor by remember(collectionId) { mutableStateOf<Long?>(null) }
    var launchResume by remember(collectionId) { mutableStateOf(false) }
    val launchFocus = remember { androidx.compose.ui.focus.FocusRequester() }
    LaunchedEffect(launchFor) { if (launchFor != null) runCatching { launchFocus.requestFocus() } }
    BackHandler(enabled = launchFor != null || expanded != null) { launchFor = null; expanded = null; addOpen = null; coreOpen = null }
    // A game no installed core can run is not listed at all (the list shows only what can be played).
    val games = (if (collectionId == null) all else CollectionRules.gamesOf(all, members[collectionId].orEmpty())).filter { vm.coreFor(it) != null }
    val cols = collections.orEmpty()
    // Series (see [seriesOf]) are tabs across the top; the selected tab's games are listed under them. Fewer than two tabs = a plain list.
    val cats = remember(games, tick, all.size) { categoriesOf(games) }
    var catSel by remember(collectionId) { mutableStateOf<String?>(null) }
    val cat = cats.firstOrNull { it.name == catSel } ?: cats.firstOrNull()
    val rows = cat?.rows.orEmpty()
    // Shoulder buttons step the selected tab (stops at the ends). A press that happened before this list appeared is ignored.
    val stepSeen = remember { intArrayOf(catStep.second) }
    LaunchedEffect(catStep) {
        if (catStep.second == stepSeen[0]) return@LaunchedEffect
        stepSeen[0] = catStep.second
        val i = cats.indexOfFirst { it === cat }
        if (i < 0) return@LaunchedEffect
        val to = (i + catStep.first).coerceIn(0, cats.lastIndex)
        if (to != i) { launchFor = null; expanded = null; addOpen = null; coreOpen = null; catSel = cats[to].name }
    }
    if (collectionId == null && games.isEmpty()) {
        Box(Modifier.fillMaxSize(), contentAlignment = Alignment.Center) {
            Text(if (scanning) "SCANNING..." else "NO GAMES YET\nRun the Nebulos Mac builder to add games.", textAlign = TextAlign.Center,
                style = MaterialTheme.typography.bodyLarge, color = MaterialTheme.colorScheme.onSurfaceVariant)
        }
        return
    }
    // The View setting: the same games as names in a list, or as box art in a grid. The launch panel and the options then open in a sheet over the grid.
    val viewMode = vm.viewMode.collectAsStateWithLifecycle().value
    val boxMode = viewMode == "art" || viewMode == "timeline"
    // Art view: one tab per collection, in the HUD bar; L1 / R1 step them. A collection's own games only are in the grid.
    val artKeys = remember(rows) { rows.map { groupOf(it.g) }.distinct() }      // Metroid and Metroid Prime are one tab
    val artSel by vm.artSel.collectAsStateWithLifecycle()
    val artOn = viewMode == "art"
    // The Timeline has one tab per collection that has a timeline (see [TIMELINE_SPECS]).
    val tabKeys = if (viewMode == "timeline") artKeys.filter { it in TIMELINE_SPECS } else artKeys
    val artKey = tabKeys.firstOrNull { it == artSel } ?: tabKeys.firstOrNull()
    androidx.compose.runtime.DisposableEffect(boxMode, tabKeys, viewMode) {
        vm.artTabs.value = if (boxMode && viewMode != "timeline") tabKeys.map { it to artLabel(it) } else emptyList()
        onDispose { vm.artTabs.value = emptyList() }
    }
    val artStepSeen = remember { intArrayOf(catStep.second) }
    LaunchedEffect(catStep) {
        if (catStep.second == artStepSeen[0]) return@LaunchedEffect
        artStepSeen[0] = catStep.second
        if (!boxMode) return@LaunchedEffect
        val i = tabKeys.indexOf(artKey)
        if (i < 0) return@LaunchedEffect
        val to = (i + catStep.first).coerceIn(0, tabKeys.lastIndex)
        if (to != i) { launchFor = null; expanded = null; addOpen = null; coreOpen = null; vm.artSel.value = tabKeys[to] }
    }
    val artRows = if (artOn && artKey != null) rows.filter { groupOf(it.g) == artKey } else rows
    val depthMode = vm.depthMode.collectAsStateWithLifecycle().value
    val showArt = vm.showArt.collectAsStateWithLifecycle().value
    val depthOn = true      // the layered, zoomed covers always show; the tilt (ON) is the only difference
    val tileFocus = remember { HashMap<Long, FocusRequester>() }
    var lastTile by remember { mutableStateOf<Long?>(null) }
    var focusedTitle by remember { mutableStateOf<String?>(null) }
    LaunchedEffect(artKey) {
        if (!artOn) return@LaunchedEffect
        focusedTitle = null
        rows.firstOrNull { groupOf(it.g) == artKey }?.let { r -> kotlinx.coroutines.delay(120); runCatching { tileFocus[r.g.id]?.requestFocus() } }
    }
    val sheetOpen = launchFor != null || expanded != null
    LaunchedEffect(sheetOpen) {
        if (!sheetOpen && boxMode) lastTile?.let { id -> kotlinx.coroutines.delay(60); runCatching { tileFocus[id]?.requestFocus() } }
    }
    fun openGame(g: GameEntity) {
        lastTile = g.id
        addOpen = null; coreOpen = null
        if (launchFor == g.id) launchFor = null
        else if (vm.coreFor(g) == null) { launchFor = null; expanded = null; vm.launch(ctx, g) }
        else { expanded = null; launchResume = vm.hasSaveState(ctx, g); launchFor = g.id }
    }
    Box(Modifier.fillMaxSize()) {
    Column(Modifier.fillMaxSize()) {
    if (cats.size > 1) Row(Modifier.fillMaxWidth().horizontalScroll(rememberScrollState()).padding(horizontal = 16.dp, vertical = 6.dp), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        cats.forEach { c ->
            TabButton(c.label, selected = c === cat, modifier = Modifier.widthIn(min = 70.dp, max = 220.dp)) {
                launchFor = null; expanded = null; addOpen = null; coreOpen = null; catSel = c.name
            }
        }
    }
    // Pull the list down (touch) to reload the game list; the spinner shows while the scan runs.
    PullToRefreshBox(isRefreshing = scanning, onRefresh = { vm.rescan() }, modifier = Modifier.weight(1f).fillMaxWidth()) {
    if (viewMode == "timeline") androidx.compose.runtime.key(artKey) { androidx.compose.runtime.CompositionLocalProvider(LocalDepthIdleOnly provides (depthMode == 0)) { TimelineView(showArt, TIMELINE_SPECS.filterKeys { it in tabKeys }.values.toList().ifEmpty { listOf(ZELDA_TIMELINE) }, games, tick, tileFocus, focusedTitle, depthOn && showArt, onFocused = { focusedTitle = it.title; lastTile = it.id }, onOpen = ::openGame) } } else
    if (boxMode) androidx.compose.runtime.key(artKey) { androidx.compose.runtime.CompositionLocalProvider(LocalDepthIdleOnly provides (depthMode == 0)) { BoxArtGrid(artRows, tick, launching, tileFocus, focusedTitle, depthOn, onFocused = { focusedTitle = it.title; lastTile = it.id }, onOpen = ::openGame) } } else
    LazyColumn(Modifier.fillMaxSize()) {
        if (launching) item { Text("PREPARING ROM...", Modifier.padding(16.dp), color = MaterialTheme.colorScheme.primary, style = MaterialTheme.typography.labelMedium) }
        if (collectionId != null && games.isEmpty()) item(key = "empty") {
            FocusLine("NO GAMES - PRESS A TO EDIT", dim = true, onClick = { vm.editCollection(collectionId) })
        }
        items(rows, key = { it.g.id }) { row ->
            val g = row.g
            val sys = sysOf(g)
            val core = remember(g, tick, all.size, g.coreOverride) { vm.coreFor(g) }
            // Opens the launch panel under the game (a game with no core just launches, which explains why it can't).
            val open = {
                addOpen = null; coreOpen = null
                if (launchFor == g.id) launchFor = null
                else if (core == null) { launchFor = null; expanded = null; vm.launch(ctx, g) }
                else { expanded = null; launchResume = vm.hasSaveState(ctx, g); launchFor = g.id }
            }
            Column {
                FocusLine(
                    (if (g.favorite) "* " else "") + (if (row.grouped && g.system != "PS2") titleInSeries(g.title) else g.title) + if (core == null) " (NO CORE)" else "",
                    Modifier.onPreviewKeyEvent { e ->
                        // A acts on key up, like a tap; the press itself is consumed so the line does not also see it as a click.
                        if (e.key == Key.ButtonA) { if (e.type == KeyEventType.KeyUp) open(); true } else false
                    },
                    dim = core == null,
                    tint = null,
                    onClick = open
                )
                if (launchFor == g.id) LaunchPanel(launchResume, launchFocus,
                    onResume = { launchFor = null; vm.launch(ctx, g) }, onStart = { launchFor = null; vm.launch(ctx, g, fresh = launchResume) }, onOptions = { launchFor = null; expanded = g.id })
                if (expanded == g.id) OptionsPanel(vm, g, collectionId, cols, members, addOpen, coreOpen, optFocus, { addOpen = it }, { coreOpen = it }, { expanded = null })
            }
        }
    }
    }
    }
    // Box Art: the launch panel / options of the opened game, in a sheet at the bottom of the grid (focus stays inside it; B closes it).
    if (boxMode && sheetOpen) {
        val sg = games.firstOrNull { it.id == (launchFor ?: expanded) }
        if (sg != null) Box(Modifier.fillMaxSize().background(Color(0xB3000000)).pointerInput(Unit) { detectTapGestures { launchFor = null; expanded = null; addOpen = null; coreOpen = null } }, contentAlignment = Alignment.BottomCenter) {
            Column(Modifier.focusProperties { exit = { FocusRequester.Cancel } }.focusGroup().fillMaxWidth().background(Color.Black)
                .border(androidx.compose.foundation.BorderStroke(2.dp, Color.White)).pointerInput(Unit) { detectTapGestures { } }.padding(vertical = 8.dp)) {
              androidx.compose.runtime.CompositionLocalProvider(com.noryan.nebulos.ui.components.LocalMonoMenu provides true) {
                Text(sg.title.uppercase(), Modifier.fillMaxWidth().padding(horizontal = 16.dp, vertical = 4.dp), style = MaterialTheme.typography.titleSmall, color = Color.White, maxLines = 2, textAlign = TextAlign.Center)
                if (launchFor == sg.id) LaunchPanel(launchResume, launchFocus,
                    onResume = { launchFor = null; vm.launch(ctx, sg) }, onStart = { launchFor = null; vm.launch(ctx, sg, fresh = launchResume) }, onOptions = { launchFor = null; expanded = sg.id })
                if (expanded == sg.id) OptionsPanel(vm, sg, collectionId, cols, members, addOpen, coreOpen, optFocus, { addOpen = it }, { coreOpen = it }, { expanded = null })
              }
            }
        }
    }
    }
}

/** RESUME (only with a save state) / START / OPTIONS, in one row: the launch panel of a game (under its line in the list, or in the Box Art sheet). */
@Composable
private fun LaunchPanel(resume: Boolean, launchFocus: FocusRequester, onResume: () -> Unit, onStart: () -> Unit, onOptions: () -> Unit) {
    Box(Modifier.fillMaxWidth(), contentAlignment = Alignment.TopStart) {
        Row(Modifier.padding(start = 16.dp, top = 4.dp, bottom = 10.dp, end = 16.dp).widthIn(max = 600.dp).fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            // The first button is the one that continues: RESUME with a save state, else START.
            if (resume) OptionButton("RESUME", Modifier.weight(1f).focusRequester(launchFocus), onClick = onResume)
            OptionButton("START", Modifier.weight(1f).then(if (resume) Modifier else Modifier.focusRequester(launchFocus)), onClick = onStart)
            OptionButton("OPTIONS", Modifier.weight(1f), onClick = onOptions)
        }
    }
}

/** A setting with a few choices side by side in one pill, the chosen one filled orange (the same control as Accreator's View setting). */
@Composable
internal fun SegmentedRow(label: String, options: List<String>, selected: Int, onSelect: (Int) -> Unit) {
    val pill = RoundedCornerShape(8.dp)
    Row(Modifier.fillMaxWidth().padding(horizontal = 16.dp, vertical = 4.dp), verticalAlignment = Alignment.CenterVertically) {
        Text(label, Modifier.weight(1f), style = MaterialTheme.typography.titleMedium, color = MaterialTheme.colorScheme.onSurface)
        Row(Modifier.clip(pill).background(Color(0xFF1B1B20)).border(androidx.compose.foundation.BorderStroke(2.dp, Color(0xFF2A2A31)), pill)) {
            options.forEachIndexed { i, text ->
                val src = remember { androidx.compose.foundation.interaction.MutableInteractionSource() }
                val focused by src.collectIsFocusedAsState()
                val on = i == selected
                Text(text, Modifier.background(if (on) Color(0xFFFF6B4A) else Color.Transparent)
                    .border(androidx.compose.foundation.BorderStroke(if (focused) 3.dp else 0.dp, if (focused) Color.White else Color.Transparent), pill)
                    .onPreviewKeyEvent { e -> if (e.key == Key.ButtonA) { if (e.type == KeyEventType.KeyUp) onSelect(i); true } else false }
                    .clickable(interactionSource = src, indication = null) { onSelect(i) }
                    .padding(horizontal = 18.dp, vertical = 8.dp),
                    style = MaterialTheme.typography.titleSmall, color = if (on) Color(0xFF14080A) else Color(0xFFE6E6EA), maxLines = 1)
            }
        }
    }
}

/** A game's OPTIONS: remove from / add to a collection, and which core runs it. A narrow stack of in-game-menu-style buttons. */
@Composable
private fun OptionsPanel(
    vm: MainViewModel, g: GameEntity, collectionId: Long?, cols: List<com.noryan.nebulos.data.CollectionEntity>, members: Map<Long, Set<Long>>,
    addOpen: Long?, coreOpen: Long?, optFocus: FocusRequester, setAddOpen: (Long?) -> Unit, setCoreOpen: (Long?) -> Unit, close: () -> Unit,
) {
    val sys = sysOf(g)
    val cands = sys?.let { CoreRouter.candidatesFor(it, g.gameId, title = g.title) }.orEmpty()
    val auto = sys?.let { CoreRouter.autoChoice(it, g.title, gameId = g.gameId) }
    val chosen = CoreRouter.resolveOverride(g.coreOverride, cands)
    val autoLabel = "AUTO" + (auto?.displayName?.let { " ($it)" } ?: "")
    Box(Modifier.fillMaxWidth(), contentAlignment = Alignment.TopStart) {
        Column(Modifier.padding(start = 16.dp, top = 4.dp, bottom = 10.dp).widthIn(max = 296.dp).fillMaxWidth(), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            if (collectionId != null)
                OptionButton("REMOVE FROM COLLECTION", Modifier.focusRequester(optFocus)) { vm.setMember(collectionId, g.id, false); close() }
            if (cols.isNotEmpty()) {
                OptionButton("ADD TO COLLECTION", if (collectionId == null) Modifier.focusRequester(optFocus) else Modifier, selected = addOpen == g.id) { setAddOpen(if (addOpen == g.id) null else g.id) }
                if (addOpen == g.id) SubMenu {
                    cols.forEach { c ->
                        val inIt = g.id in members[c.id].orEmpty()
                        OptionButton((if (inIt) "[X] " else "[ ] ") + CollectionRules.tabLabel(c.name), selected = inIt, small = true, flat = true) { vm.setMember(c.id, g.id, !inIt) }
                    }
                }
            }
            // One CORE field. Closed: a single button. Open: the same box grows, with the current choice as its header
            // and every other core that can run this game listed under it.
            val current = "CORE: " + (chosen?.displayName ?: autoLabel)
            if (coreOpen != g.id) {
                OptionButton(current, if (collectionId == null && cols.isEmpty()) Modifier.focusRequester(optFocus) else Modifier) { setCoreOpen(g.id) }
            } else ExpandBox(
                header = { OptionButton(current, selected = true, flat = true) { setCoreOpen(null) } },
            ) {
                // Everything except what the header already shows (AUTO resolves to [auto], so it is not listed again).
                val others = cands.filter { it.id != chosen?.id && (chosen != null || it.id != auto?.id) }
                if (chosen != null) OptionButton(autoLabel, small = true, flat = true) { vm.setGameCore(g, null); setCoreOpen(null) }
                others.forEach { c -> OptionButton(c.displayName, small = true, flat = true) { vm.setGameCore(g, c.id); setCoreOpen(null) } }
                if (chosen == null && others.isEmpty()) Text("NO OTHER CORES FOR THIS SYSTEM", Modifier.padding(8.dp).fillMaxWidth(),
                    style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurfaceVariant, textAlign = TextAlign.Center)
            }
        }
    }
}

/** The Art view: the games as square covers (the CLEAN set: no system marking), four across; the focused game's name floats over the bottom edge. */
@Composable
private fun BoxArtGrid(rows: List<ListRow>, tick: Int, launching: Boolean, tileFocus: HashMap<Long, FocusRequester>, focusedTitle: String?, depth: Boolean, onFocused: (GameEntity) -> Unit, onOpen: (GameEntity) -> Unit) {
    val ctx = LocalContext.current
    val tilt = if (!LocalDepthIdleOnly.current) rememberTilt() else remember { mutableStateOf(androidx.compose.ui.geometry.Offset.Zero) }     // the sensor runs only while the Depth view is on screen
    // The grid fills the whole area down to the screen edge; the focused game's name floats over its bottom edge.
    Box(Modifier.fillMaxSize()) {
        LazyVerticalGrid(GridCells.Fixed(4), Modifier.fillMaxSize(), contentPadding = PaddingValues(start = 12.dp, top = 12.dp, end = 12.dp, bottom = 40.dp),
            horizontalArrangement = Arrangement.spacedBy(10.dp), verticalArrangement = Arrangement.spacedBy(10.dp)) {
            if (launching) item(span = { GridItemSpan(maxLineSpan) }) { Text("PREPARING ROM...", Modifier.padding(4.dp), color = MaterialTheme.colorScheme.primary, style = MaterialTheme.typography.labelMedium) }
            // Same order as the list (collections, each in release order). A new collection starts on a new line; a bigger gap separates the groups of collections.
            var prev: ListRow? = null
            for (row in rows) {
                val before = prev
                prev = row
                val newCollection = before == null || collectionOf(before.g) != collectionOf(row.g)
                if (before != null && newCollection) {
                    val wide = groupOf(before.g) != groupOf(row.g)
                    item(key = "break-${row.g.id}", span = { GridItemSpan(maxLineSpan) }) { Spacer(Modifier.fillMaxWidth().height(if (wide) 16.dp else 0.dp)) }
                }
                item(key = row.g.id) {
                    val g = row.g
                    // The clean square; a game without one falls back to the marked square, then the plain cover.
                    val art = remember(g.id, tick) { BoxArt.loadCleanSquare(ctx, g) ?: BoxArt.loadSquare(ctx, g) ?: BoxArt.load(ctx, g) }
                    // Depth view: a game with both layers floats its logo over its art as the Nova tilts; any other game shows its flat cover.
                    val layers = if (depth) remember(g.id, tick) { BoxArt.loadDepth(ctx, g) } else null
                    CoverTile(g, art, Modifier.focusRequester(tileFocus.getOrPut(g.id) { FocusRequester() }), { onFocused(g) }, { onOpen(g) }, layers, tilt)
                }
            }
        }
        if (!focusedTitle.isNullOrEmpty()) Text(focusedTitle.uppercase(), Modifier.align(Alignment.BottomCenter).fillMaxWidth().background(Color.Black.copy(alpha = 0.72f)).padding(horizontal = 16.dp, vertical = 4.dp),
            style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.onSurfaceVariant, maxLines = 1, textAlign = TextAlign.Center)
    }
}

/**
 * Like a TV's ambient backlight: the colours along the cover's edge, as nine stops round it clockwise from the right-hand edge (right, bottom-right, bottom, bottom-left, left, top-left, top,
 * top-right, right again), each brightened so it glows. Null (a plain white halo) when the game has no art.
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
        hsv[1] = (hsv[1] * 1.15f).coerceAtMost(1f); hsv[2] = hsv[2].coerceIn(0.8f, 1f)
        return Color(android.graphics.Color.HSVToColor(hsv))
    }
    val m = n / 2; val e = n - 1
    val right = avg(e, m); val br = avg(e, e); val bottom = avg(m, e); val bl = avg(0, e); val left = avg(0, m); val tl = avg(0, 0); val top = avg(m, 0); val tr = avg(e, 0)
    return listOf(right, br, bottom, bl, left, tl, top, tr, right)
}

/** The focused Timeline game's halo: a soft white glow (rings, each wider and fainter) that slowly breathes, and small flecks, each in the colour of the border where it starts, that rise (some behind the cover, some in front of it) and fade out of it now and then. */
@Composable
private fun HealingGlow(fade: Float, edge: List<Color>?, front: Boolean = false) {
    val tr = androidx.compose.animation.core.rememberInfiniteTransition(label = "glow")
    val drift by tr.animateFloat(0f, 1f, androidx.compose.animation.core.infiniteRepeatable(androidx.compose.animation.core.tween(7000, easing = androidx.compose.animation.core.LinearEasing)), label = "drift")
    val pulse by tr.animateFloat(0f, 1f, androidx.compose.animation.core.infiniteRepeatable(androidx.compose.animation.core.tween(3200, easing = androidx.compose.animation.core.FastOutSlowInEasing), androidx.compose.animation.core.RepeatMode.Reverse), label = "pulse")
    // Every selection draws its own random flecks (this composable enters the composition each time a game is selected): where each one starts on the tile's edge,
    // when in its life it begins, how fast it goes (whole loops, so the 7 s cycle has no jump) and how big it is.
    val flecks = remember {
        val r = java.util.Random()
        List(if (front) 8 else 10) { floatArrayOf(r.nextFloat(), r.nextFloat() * 6.2832f, (1 + r.nextInt(2)).toFloat(), if (front) 0.55f + r.nextFloat() * 0.45f else 0.85f + r.nextFloat() * 0.3f, r.nextFloat()) }   // phase, angle, speed, edge distance, size
    }
    androidx.compose.foundation.Canvas(Modifier.fillMaxSize()) {
        val w = size.width; val h = size.height
        val glow = (0.55f + 0.4f * pulse) * fade
        val steps = if (front) 0 else 46      // the front layer is only flecks (the glow itself stays behind the cover)
        for (k in 1..steps) {
            val t = k / steps.toFloat()
            val grow = 0.62.dp.toPx() * k
            val ring = if (edge == null) androidx.compose.ui.graphics.SolidColor(Color.White) else androidx.compose.ui.graphics.Brush.sweepGradient(*edge.mapIndexed { n, c -> n / (edge.size - 1f) to c }.toTypedArray(), center = androidx.compose.ui.geometry.Offset(w / 2f, h / 2f))
            drawRoundRect(ring, topLeft = androidx.compose.ui.geometry.Offset(-grow, -grow), size = androidx.compose.ui.geometry.Size(w + grow * 2, h + grow * 2),
                cornerRadius = androidx.compose.ui.geometry.CornerRadius(6.dp.toPx() + grow), alpha = glow * 0.6f * (1f - t) * (1f - t), style = androidx.compose.ui.graphics.drawscope.Stroke(width = 1.6.dp.toPx()))
        }
        // Flecks: each starts on the edge of the tile, drifts up and outward, and fades in and out over its life (whole loops, so the 7 s cycle has no jump)
        for (f in flecks) {
            val life = (drift * f[2] + f[0]) % 1f
            val a = f[1]
            val x = w / 2f + kotlin.math.cos(a) * w * 0.52f * f[3] + kotlin.math.cos(a) * life * w * 0.18f
            val y = h / 2f + kotlin.math.sin(a) * h * 0.52f * f[3] - life * h * 0.30f + kotlin.math.sin(a) * life * h * 0.08f
            val alpha = (kotlin.math.sin(Math.PI * life).toFloat()).let { it * it } * 0.95f * fade
            val r = (0.7f + f[4] * 0.7f).dp.toPx()
            // the colour of the part of the border the fleck leaves from: the same clockwise stops as the halo (angle 0 = right)
            val col = if (edge == null) Color.White else {
                val pos = (((a / 6.2832f) % 1f) + 1f) % 1f * (edge.size - 1)
                val i0 = pos.toInt().coerceAtMost(edge.size - 2)
                androidx.compose.ui.graphics.lerp(edge[i0], edge[i0 + 1], pos - i0)
            }
            if (front) {      // a fleck in front of the cover gets a soft drop shadow (two dark discs, a little down and right, the wider one fainter)
                drawCircle(Color.Black, r * 2.2f, androidx.compose.ui.geometry.Offset(x + 1.2.dp.toPx(), y + 1.8.dp.toPx()), alpha = alpha * 0.22f)
                drawCircle(Color.Black, r * 1.5f, androidx.compose.ui.geometry.Offset(x + 0.8.dp.toPx(), y + 1.2.dp.toPx()), alpha = alpha * 0.45f)
            }
            drawCircle(col, r, androidx.compose.ui.geometry.Offset(x, y), alpha = alpha)
        }
    }
}

/**
 * One place on the Zelda timeline: [keys] are fragments of the game titles that sit here (a leading "=" = the whole title; empty = a blank placeholder for a game that is not in the
 * library yet; two or more = a stack of games the user flips through with up / down); [col]/[row] its cell (columns are 1.375 tiles apart, the line runs through the 0.375-tile gap).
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

/** The collections that have a Timeline, by tab key (see [groupOf]). */
private val TIMELINE_SPECS = mapOf("The Legend of Zelda" to ZELDA_TIMELINE, "Metroid" to METROID_TIMELINE)

/**
 * The Timeline view (Zelda games only for now): the games in the order of the Zelda timeline from left to right, joined by white lines (one tile long) that draw outward,
 * left to right, when the view opens. After Ocarina of Time the line splits into three (Wind Waker up, A Link to the Past straight on, Majora's Mask down), all three
 * in one column. The strip is wider than the screen: it scrolls sideways as the focus moves. A stack of games shares one place: up / down flips through it.
 */
/** Deep-space backdrop for the Timeline: pure black and three layers of stars that drift slower than the strip (parallax) and twinkle. */
@Composable
private fun SpaceBackdrop(scroll: androidx.compose.foundation.ScrollState, extraTop: androidx.compose.ui.unit.Dp = 0.dp) {
    val stars = remember {
        val r = java.util.Random(7)
        List(110) { floatArrayOf(r.nextFloat(), r.nextFloat(), 0.5f + r.nextFloat() * 1.3f, r.nextInt(3).toFloat(), r.nextFloat() * 6.28f, r.nextInt(5).toFloat()) }
    }
    val tw by androidx.compose.animation.core.rememberInfiniteTransition(label = "stars").animateFloat(0f, 6.2832f,
        androidx.compose.animation.core.infiniteRepeatable(androidx.compose.animation.core.tween(6000, easing = androidx.compose.animation.core.LinearEasing)), label = "tw")
    androidx.compose.foundation.Canvas(Modifier.fillMaxWidth().fillMaxHeight().layout { m, c -> val extra = extraTop.roundToPx(); val pl = m.measure(c.copy(maxHeight = c.maxHeight + extra, minHeight = c.maxHeight + extra)); layout(pl.width, pl.height - extra) { pl.place(0, -extra) } }) {
        drawRect(androidx.compose.ui.graphics.Brush.verticalGradient(listOf(Color.Black, Color.Black, Color.Black)))
        val w = size.width; val h = size.height
        val sx = scroll.value.toFloat()
        val speeds = floatArrayOf(0.03f, 0.07f, 0.13f)      // how far each star layer follows the scroll (halved)
        stars.forEach { s ->
            val layer = s[3].toInt()
            val x = (((s[0] * w - sx * speeds[layer]) % w) + w) % w
            val a = (0.45f + 0.55f * (0.5f + 0.5f * kotlin.math.sin(tw * (1 + layer) + s[4]))) * (0.5f + 0.25f * layer)
            drawCircle(Color.White.copy(alpha = a.coerceIn(0f, 1f)), s[2] * (0.6f + 0.3f * layer) * density, androidx.compose.ui.geometry.Offset(x, s[1] * h))
        }
    }
}

/** The game the Timeline last had selected: kept outside the screen so coming back from Settings (or a game) opens on the same place. */
private var lastTimelineGame: Long? = null

@Composable
private fun TimelineView(showArt: Boolean, specs: List<TimelineSpec>, games: List<GameEntity>, tick: Int, tileFocus: HashMap<Long, FocusRequester>, focusedTitle: String?, depth: Boolean, onFocused: (GameEntity) -> Unit, onOpen: (GameEntity) -> Unit) {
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
    val tilt = if (!LocalDepthIdleOnly.current) rememberTilt() else remember { mutableStateOf(androidx.compose.ui.geometry.Offset.Zero) }     // the depth effect: the sensor runs only while it is on
    var selected by remember { mutableStateOf(found.indexOfFirst { l -> lastTimelineGame != null && l.any { it.id == lastTimelineGame } }.coerceAtLeast(0)) }      // the focused place (index into places); starts on the game that was selected before
    var grown by remember { mutableStateOf(-1) }     // the place shown at the selected size: set once the camera has centred it     // false until a tile takes focus: until then every tile shows at the unselected size, so the selected one grows (with its art zoom) when it is focused
    val scroll = rememberScrollState()
    val firstScroll = remember { booleanArrayOf(true) }
    val density = androidx.compose.ui.platform.LocalDensity.current
    androidx.compose.foundation.layout.BoxWithConstraints(Modifier.fillMaxSize()) {
        val tile = minOf(maxWidth / 5.2f, maxHeight / 4.1f) * 1.1f
        val vgap = -tile * 0.4f      // negative: the top and bottom lines sit 0.6 of a tile from the middle one, closer than a tile (the games are spread along the line instead)
        val sidePad = (maxWidth - tile) / 2f          // room on both ends so even the first and last game can sit in the middle of the screen
        val stripW = tile * (places.maxOf { it.node.col } * 1.375f + 2f)
        val contentW = sidePad * 2 + stripW
        val secStep = tile * 2.15f       // how far one timeline's middle line is from the next one's: just under the lower line of the timeline above (a tile and a bit below it), so the next timeline peeks into the bottom of the screen
        fun xOf(col: Float) = sidePad + tile * (col * 1.375f)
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
        // The whole strip slides up or down so the selected game is always in the middle of the screen (the middle line is already there).
        val shiftTarget = maxHeight / 2f - (yOf(places[selected].sec, places[selected].node.row) + tile / 2f)
        val shift by androidx.compose.animation.core.animateDpAsState(shiftTarget, androidx.compose.animation.core.tween(200), label = "shift")
        SpaceBackdrop(scroll, 64.dp)      // reaches up behind the HUD bar, which has no background of its own
        // Moving between places: left / right go to the previous / next game in time within the current timeline, whichever line it is on (every place has its own column, so the columns are the
        // order). Up / down go to the timeline above / below (the nearest game by column); on a stack they flip it first and leave it only past its first / last game. Places with no game are skipped.
        fun hop(down: Boolean): Boolean {
            val cur = places[selected]
            val sec = cur.sec + if (down) 1 else -1
            val to = places.indices.filter { places[it].sec == sec && found[it].isNotEmpty() }
                .minWithOrNull(compareBy({ kotlin.math.abs(places[it].node.col - cur.node.col) }, { places[it].node.col })) ?: return false
            runCatching { tileFocus[found[to][0].id]?.requestFocus() }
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
            if (e.type == KeyEventType.KeyDown && to != null) runCatching { tileFocus[found[to][0].id]?.requestFocus() }
            true
        }
        Box(Modifier.fillMaxSize().then(nav).horizontalScroll(scroll)) {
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
                            else listOf(androidx.compose.ui.geometry.Offset(x0, y0), androidx.compose.ui.geometry.Offset(minOf(x0 + (tile * 0.375f).toPx(), x2), y2), androidx.compose.ui.geometry.Offset(x2, y2))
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
                            val shape = RoundedCornerShape(6.dp)
                            Box(Modifier.fillMaxSize().clip(shape).background(Color(0xFF15151A)).border(androidx.compose.foundation.BorderStroke(1.dp, Color(0xFF2A2A31)), shape))
                        } else {
                            var shown by remember(here) { mutableStateOf(here.indexOfFirst { it.id == lastTimelineGame }.coerceAtLeast(0)) }
                            val g = here[shown]
                            fun artOf(x: GameEntity) = if (!showArt) null else BoxArt.loadCleanSquare(ctx, x) ?: BoxArt.loadSquare(ctx, x) ?: BoxArt.load(ctx, x)
                            // The focused game glows like magical healing energy: a soft white glow that breathes, with small flecks of colour drifting up through it
                            val art = remember(g.id, tick) { artOf(g) }
                            // The halo belongs to the selected game from the moment of the key press (it rides along while the camera moves and the tile grows); the one left behind fades out quickly.
                            val halo by androidx.compose.animation.core.animateFloatAsState(if (isSel) 1f else 0f, androidx.compose.animation.core.tween(if (isSel) 0 else 120), label = "halo")
                            val haloColors = remember(art) { edgeColors(art) }
                            if (halo > 0.01f) HealingGlow(halo, haloColors)
                            // A stack: the next game peeks out behind the front one, two dots show which of them is in front; up / down flips
                            if (here.size > 1) {
                                val back = here[(shown + 1) % here.size]
                                val backArt = remember(back.id, tick) { artOf(back) }
                                if (backArt != null) Image(backArt, null, Modifier.fillMaxSize().offset(10.dp, (-10).dp).clip(RoundedCornerShape(6.dp)).graphicsLayer { alpha = 0.55f }, contentScale = ContentScale.Fit)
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
                            val layers = if (depth) remember(g.id, tick) { BoxArt.loadDepth(ctx, g) } else null
                            CoverTile(g, art, flip.focusRequester(tileFocus.getOrPut(here[0].id) { FocusRequester() }), { selected = i; lastTimelineGame = g.id; onFocused(g) }, { onOpen(g) }, layers, tilt, focusBorder = false, big = i == grown)
                            // some of the flecks drift in front of the cover too, so it looks surrounded by them
                            if (halo > 0.01f) HealingGlow(halo, haloColors, front = true)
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

/**
 * The Nova's tilt for the Depth view, as an offset in -1..1 on each axis (right/down edge lowered = positive), read from the accelerometer (the gravity sensor lags) and turned to the screen's own
 * axes. It is smoothed, and the neutral position follows the way the Nova is held (slowly), so the covers settle back to rest when the angle stops changing. The sensor is
 * registered only while this screen is shown and the app is in front.
 */
@Composable
private fun rememberTilt(): State<androidx.compose.ui.geometry.Offset> {
    val ctx = LocalContext.current
    val tilt = remember { mutableStateOf(androidx.compose.ui.geometry.Offset.Zero) }
    val owner = androidx.lifecycle.compose.LocalLifecycleOwner.current
    DisposableEffect(owner) {
        val sm = ctx.getSystemService(android.hardware.SensorManager::class.java)
        val sensor = sm?.getDefaultSensor(android.hardware.Sensor.TYPE_ACCELEROMETER) ?: sm?.getDefaultSensor(android.hardware.Sensor.TYPE_GRAVITY)
        var sx = 0f; var sy = 0f; var bx = 0f; var by = 0f; var first = true; var lastT = 0L
        val listener = object : android.hardware.SensorEventListener {
            override fun onSensorChanged(e: android.hardware.SensorEvent) {
                val gx = e.values[0]; val gy = e.values[1]
                // device axes -> screen axes for the current rotation
                val rot = (ctx.getSystemService(android.view.WindowManager::class.java)?.defaultDisplay?.rotation) ?: 0
                val (x, y) = when (rot) { android.view.Surface.ROTATION_90 -> -gy to gx; android.view.Surface.ROTATION_180 -> -gx to -gy; android.view.Surface.ROTATION_270 -> gy to -gx; else -> gx to gy }
                // Smoothing by time, not by sample (the sensor runs at a few hundred Hz): a small change is smoothed hard (that is the twitch), a quick change gets through almost at once.
                val t = e.timestamp
                val dt = if (first) 0f else ((t - lastT) / 1e9f).coerceIn(0f, 0.1f)
                lastT = t
                if (first) { sx = x; sy = y; bx = x; by = y; first = false }
                fun gain(delta: Float): Float { val tau = 0.10f - 0.085f * (kotlin.math.abs(delta) / 0.7f).coerceIn(0f, 1f); return 1f - kotlin.math.exp(-dt / tau) }
                sx += (x - sx) * gain(x - sx); sy += (y - sy) * gain(y - sy)
                val drift = 1f - kotlin.math.exp(-dt / 3f)                // the neutral drifts to the way the Nova is held (about 3 s)
                bx += (sx - bx) * drift; by += (sy - by) * drift
                val full = 2.5f                                          // about 15 degrees from neutral = full tilt (components are in m/s2)
                tilt.value = androidx.compose.ui.geometry.Offset(((sx - bx) / full).coerceIn(-1f, 1f), ((sy - by) / full).coerceIn(-1f, 1f))
            }
            override fun onAccuracyChanged(s: android.hardware.Sensor?, a: Int) {}
        }
        fun start() { first = true; if (sensor != null) sm.registerListener(listener, sensor, android.hardware.SensorManager.SENSOR_DELAY_FASTEST) }
        fun stop() { sm?.unregisterListener(listener); tilt.value = androidx.compose.ui.geometry.Offset.Zero }
        val ob = androidx.lifecycle.LifecycleEventObserver { _, e ->
            if (e == androidx.lifecycle.Lifecycle.Event.ON_RESUME) start() else if (e == androidx.lifecycle.Lifecycle.Event.ON_PAUSE) stop()
        }
        owner.lifecycle.addObserver(ob)
        if (owner.lifecycle.currentState.isAtLeast(androidx.lifecycle.Lifecycle.State.RESUMED)) start()
        onDispose { owner.lifecycle.removeObserver(ob); stop() }
    }
    return tilt
}

/** True in the Depth effect's "unselected" mode: the selected (focused) game shows its normal static card, the others float. */
private val LocalDepthIdleOnly = androidx.compose.runtime.staticCompositionLocalOf { false }

/** One cover of the Art grid (a square). Controller focus shows as an orange border; A / tap opens the game's launch sheet. No art: the game's name on the tile. */
@Composable
private fun CoverTile(g: GameEntity, art: ImageBitmap?, modifier: Modifier, onFocused: () -> Unit, onOpen: () -> Unit, layers: Pair<ImageBitmap, ImageBitmap>? = null, tilt: State<androidx.compose.ui.geometry.Offset>? = null, focusBorder: Boolean = true, big: Boolean? = null) {
    val src = remember { androidx.compose.foundation.interaction.MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    LaunchedEffect(focused) { if (focused) onFocused() }
    val shape = RoundedCornerShape(6.dp)
    Box(
        modifier.fillMaxWidth().aspectRatio(1f).clip(shape).background(Color(0xFF212121))
            .border(androidx.compose.foundation.BorderStroke(if (focused && focusBorder) 3.dp else 1.dp, if (focused && focusBorder) Color(0xFFFF6B4A) else Color(0xFF2A2A31)), shape)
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
    // A plain list: each setting's name on the left, its value on the right. A row that is open folds its options down under it, indented.
    Box(Modifier.fillMaxSize()) {
    LazyColumn(Modifier.fillMaxSize(), contentPadding = PaddingValues(vertical = 8.dp)) {
        item {
            if (!com.noryan.nebulos.system.Kiosk.inLockTask(ctx)) Box(Modifier.padding(horizontal = 16.dp, vertical = 4.dp)) { AppIconRow(apps) { launchApp(ctx, it) } }
        }
        item {
            var sounds by remember { mutableStateOf(com.noryan.nebulos.system.Sfx.enabled) }
            SegmentedRow("MENU SOUNDS", listOf("OFF", "ON"), if (sounds) 1 else 0) { sounds = it == 1; com.noryan.nebulos.system.Sfx.setEnabled(ctx, sounds) }
        }
        item {
            val tl by vm.timelineView.collectAsStateWithLifecycle()
            SegmentedRow("TIMELINE VIEW", listOf("OFF", "ON"), if (tl) 1 else 0) { vm.setTimelineView(it == 1) }
        }
        item {
            val art by vm.showArt.collectAsStateWithLifecycle()
            SegmentedRow("ART", listOf("OFF", "ON"), if (art) 1 else 0) { vm.setShowArt(it == 1) }
        }
        item {
            val depth by vm.depthMode.collectAsStateWithLifecycle()
            SegmentedRow("DEPTH EFFECT", listOf("OFF", "ON"), depth) { vm.setDepthMode(it) }
        }
        item {
            val isHome by rememberIsHomeApp()
            // (Android decides the home app: either choice opens its home-app screen, where it is changed)
            SegmentedRow("NEBULOS SET AS HOME LAUNCHER", listOf("OFF", "ON"), if (isHome) 1 else 0) { if ((it == 1) != isHome) openHomeAppSettings(ctx) }
        }
        item { Column { KioskSettings() } }
        item {
            val saveName = if (saveWarning != null) "APP STORAGE (WARNING)" else saveInfo?.path?.let(::friendlyPath) ?: "NOT SET UP YET"
            SettingRow("SAVE DATA FOLDER", saveName, open == "save", { toggle("save") }) {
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
        item { UpdateSettings(open == "update") { toggle("update") } }
        item { Note("Nebulos ${BuildConfig.VERSION_NAME} - GPLv3. Embedded emulator cores keep their own licenses.") }
    }
    }
}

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

/** The device's apps as a row of icons (scrolls sideways); controller focus shows as an orange border. */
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
                .border(androidx.compose.foundation.BorderStroke(if (focused) 3.dp else 2.dp, if (focused) androidx.compose.ui.graphics.Color(0xFFFF6B4A) else androidx.compose.ui.graphics.Color(0xFF2A2A31)), shape)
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


/** The bar across the top of the home screen: the time on the left; the network (Wi-Fi bars, "ETH" for a cable, a slashed Wi-Fi when offline) and the battery on the right. */
@Composable
private fun InfoBar(vm: MainViewModel) {
    val ctx = androidx.compose.ui.platform.LocalContext.current
    var pct by remember { mutableStateOf<Int?>(null) }
    var charging by remember { mutableStateOf(false) }
    androidx.compose.runtime.DisposableEffect(ctx) {
        fun read(i: Intent?) {
            val level = i?.getIntExtra(android.os.BatteryManager.EXTRA_LEVEL, -1) ?: -1
            val scale = i?.getIntExtra(android.os.BatteryManager.EXTRA_SCALE, 100) ?: 100
            if (level >= 0 && scale > 0) pct = level * 100 / scale
            charging = (i?.getIntExtra(android.os.BatteryManager.EXTRA_PLUGGED, 0) ?: 0) != 0
        }
        val rx = object : android.content.BroadcastReceiver() { override fun onReceive(c: android.content.Context?, i: Intent?) = read(i) }
        read(ctx.registerReceiver(rx, android.content.IntentFilter(Intent.ACTION_BATTERY_CHANGED)))
        onDispose { runCatching { ctx.unregisterReceiver(rx) } }
    }
    // The clock is always 24-hour and ticks every minute (and on a time or zone change).
    var time by remember { mutableStateOf(clockText(ctx)) }
    androidx.compose.runtime.DisposableEffect(ctx) {
        val rx = object : android.content.BroadcastReceiver() { override fun onReceive(c: android.content.Context?, i: Intent?) { time = clockText(ctx) } }
        val f = android.content.IntentFilter().apply { addAction(Intent.ACTION_TIME_TICK); addAction(Intent.ACTION_TIME_CHANGED); addAction(Intent.ACTION_TIMEZONE_CHANGED) }
        ctx.registerReceiver(rx, f)
        onDispose { runCatching { ctx.unregisterReceiver(rx) } }
    }
    // Network: 0 = offline, -1 = wired, 1..4 = Wi-Fi bars (4 when the signal level is not reported).
    var net by remember { mutableStateOf(0) }
    androidx.compose.runtime.DisposableEffect(ctx) {
        val cm = ctx.getSystemService(android.net.ConnectivityManager::class.java)
        val cb = object : android.net.ConnectivityManager.NetworkCallback() {
            override fun onCapabilitiesChanged(n: android.net.Network, c: android.net.NetworkCapabilities) {
                net = when {
                    c.hasTransport(android.net.NetworkCapabilities.TRANSPORT_ETHERNET) -> -1
                    c.hasTransport(android.net.NetworkCapabilities.TRANSPORT_WIFI) -> {
                        val rssi = c.signalStrength
                        if (rssi == Int.MIN_VALUE || rssi == 0) 4 else (android.net.wifi.WifiManager.calculateSignalLevel(rssi, 5) .coerceIn(0, 4)).coerceAtLeast(1)
                    }
                    else -> 4
                }
            }
            override fun onLost(n: android.net.Network) { net = 0 }
        }
        runCatching { cm.registerDefaultNetworkCallback(cb) }
        onDispose { runCatching { cm.unregisterNetworkCallback(cb) } }
    }
    // HUD look: fully transparent bar (the Timeline's stars show behind it), pixel font, square white pixel icons, no rule under it.
    val hud = Color.White
    val col = Color(0xFFD9DCEA)
    val px = com.noryan.nebulos.ui.theme.Silkscreen
    Row(
        Modifier.fillMaxWidth().zIndex(1f)      // above the starfield, which reaches up behind it
            .padding(horizontal = 16.dp, vertical = 6.dp),
        verticalAlignment = Alignment.CenterVertically
    ) {
        Text(time.uppercase(), style = MaterialTheme.typography.labelLarge.copy(fontFamily = px, letterSpacing = 1.sp), color = Color.White, maxLines = 1)
        val tabs by vm.artTabs.collectAsStateWithLifecycle()
        val sel by vm.artSel.collectAsStateWithLifecycle()
        HudTabs(tabs, sel ?: tabs.firstOrNull()?.first, px, Modifier.weight(1f).padding(horizontal = 14.dp)) { vm.artSel.value = it }
        if (net == -1) { Text("ETH", style = MaterialTheme.typography.labelMedium.copy(fontFamily = px), color = col, maxLines = 1); Spacer(Modifier.width(12.dp)) }
        else if (net > 0) { WifiIcon(net, col, hud); Spacer(Modifier.width(12.dp)) }      // no Wi-Fi: nothing is drawn
        pct?.let { p -> BatteryIcon(p, charging, col, px) }
    }
}

/** The Art view's collection tabs in the HUD bar: "L1 [ZELDA] METROID ... R1"; the selected one is white and boxed, the rest dim; the strip scrolls to keep it in view. One collection still shows. */
@Composable
private fun HudTabs(tabs: List<Pair<String, String>>, sel: String?, font: androidx.compose.ui.text.font.FontFamily, modifier: Modifier, onPick: (String) -> Unit) {
    if (tabs.isEmpty()) { Spacer(modifier); return }
    val scroll = rememberScrollState()
    val pos = remember { HashMap<String, Pair<Int, Int>>() }     // key -> (left, width) in the strip
    var viewW by remember { mutableStateOf(0) }
    LaunchedEffect(sel, viewW, tabs) { pos[sel]?.let { (l, w) -> scroll.animateScrollTo((l + w / 2 - viewW / 2).coerceAtLeast(0)) } }
    val dim = Color(0xFF8A8D9C)
    Row(modifier, verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.Center) {
        Row(Modifier.weight(1f, fill = false).onSizeChanged { viewW = it.width }.horizontalScroll(scroll).padding(horizontal = 10.dp), horizontalArrangement = Arrangement.spacedBy(6.dp), verticalAlignment = Alignment.CenterVertically) {
            tabs.forEach { (key, label) ->
                val on = key == sel
                Text(label, Modifier.onGloballyPositioned { pos[key] = it.positionInParent().x.toInt() to it.size.width }
                    .border(androidx.compose.foundation.BorderStroke(if (on) 1.dp else 0.dp, Color.White), RoundedCornerShape(2.dp))
                    .focusProperties { canFocus = false }.clickable { onPick(key) }.padding(horizontal = 8.dp, vertical = 3.dp),   // touch only: the shoulder buttons are the controller's way
                    
                    style = MaterialTheme.typography.labelMedium.copy(fontFamily = font, letterSpacing = 1.sp), color = if (on) Color.White else dim, maxLines = 1, softWrap = false)
            }
        }
    }
}

private fun clockText(ctx: android.content.Context): String = java.text.SimpleDateFormat("HH:mm", java.util.Locale.US).format(java.util.Date())   // 24-hour, whatever the system setting says

/** Wi-Fi as four rising square pixel bars, [bars] (0..4) lit in the HUD colour; 0 = offline: all dim with a slash. */
@Composable
private fun WifiIcon(bars: Int, color: Color, accent: Color) {
    androidx.compose.foundation.Canvas(Modifier.size(width = 22.dp, height = 14.dp)) {
        val bw = 4.dp.toPx(); val gap = 1.5.dp.toPx(); val unit = size.height / 4f
        for (i in 1..4) {
            val h = unit * i
            drawRect(if (bars >= i) (if (bars >= 3) accent else color) else color.copy(alpha = 0.22f), androidx.compose.ui.geometry.Offset((i - 1) * (bw + gap), size.height - h), androidx.compose.ui.geometry.Size(bw, h))
        }
        if (bars == 0) drawLine(Color.White, androidx.compose.ui.geometry.Offset(0f, size.height), androidx.compose.ui.geometry.Offset(size.width, 0f), 2.dp.toPx())
    }
}

/** Battery: just the percentage, at the far right (no icon). */
@Composable
private fun BatteryIcon(pct: Int, charging: Boolean, color: Color, font: androidx.compose.ui.text.font.FontFamily) {
    Text("$pct%", style = MaterialTheme.typography.labelMedium.copy(fontFamily = font), color = color, maxLines = 1, softWrap = false)
}
