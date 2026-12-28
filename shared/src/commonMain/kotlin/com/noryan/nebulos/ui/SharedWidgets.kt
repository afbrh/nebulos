package com.noryan.nebulos.ui

import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.draw.alpha
import androidx.compose.animation.core.animateFloat
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.focusGroup
import androidx.compose.foundation.focusable
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.interaction.collectIsFocusedAsState
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyListScope
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.GridItemSpan
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items as gridItems
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.pulltorefresh.PullToRefreshBox
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.focusProperties
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.input.key.*
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.layout.ContentScale
import androidx.compose.ui.layout.LayoutCoordinates
import androidx.compose.ui.layout.layout
import androidx.compose.ui.layout.onGloballyPositioned
import androidx.compose.ui.layout.onSizeChanged
import androidx.compose.ui.layout.positionInParent
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.zIndex
import com.noryan.nebulos.api.ui.CoverGlow
import com.noryan.nebulos.api.ui.coverGlow
import com.noryan.nebulos.api.ui.glowRings
import kotlinx.coroutines.launch
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.runtime.CompositionLocalProvider
import com.noryan.nebulos.shared.COVER_RADIUS
import com.noryan.nebulos.ui.components.FocusLine
import com.noryan.nebulos.ui.components.LocalListIndent


/** START, with RESUME above it when the game has a save state, drawn on the game's cover (which is dimmed behind them). */
@OptIn(androidx.compose.ui.ExperimentalComposeUiApi::class)
@Composable
fun CoverButtons(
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
            var sel by remember(id) { mutableStateOf(0) }
            com.noryan.nebulos.shared.MenuPad.Handler { b ->
                when (b) {
                    com.noryan.nebulos.shared.MenuButton.UP, com.noryan.nebulos.shared.MenuButton.DOWN -> if (resume) sel = 1 - sel
                    com.noryan.nebulos.shared.MenuButton.A -> if (resume && sel == 0) onResume() else onStart()
                    com.noryan.nebulos.shared.MenuButton.B -> onClose()
                    else -> {}
                }
                true      // nothing behind the buttons moves while they are up
            }
            val pad = com.noryan.nebulos.shared.MenuPad.used
            if (resume) CoverButton("RESUME", Modifier.focusRequester(launchFocus), pad && sel == 0, onResume)
            CoverButton("START", if (resume) Modifier else Modifier.focusRequester(launchFocus), pad && (!resume || sel == 1), onStart)
        }
    }
}

/** A button on a game's cover: black with white text; the focused one has the selected game's glowing border, in the same colours. */
@Composable
fun CoverButton(text: String, modifier: Modifier, chosen: Boolean = false, onClick: () -> Unit) {
    val src = remember { androidx.compose.foundation.interaction.MutableInteractionSource() }
    val hasFocus by src.collectIsFocusedAsState()
    val focused = chosen || (hasFocus && !com.noryan.nebulos.shared.MenuPad.used)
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
fun SegmentedRow(label: String, options: List<String>, selected: Int, onSelect: (Int) -> Unit) {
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

/**
 * A Settings row that does something: its name on the left, a button on the right, as the Nova's ANDROID SETTINGS / OPEN row. The button is as wide
 * as an OFF / ON selector (laid out unseen underneath), so it lines up with the toggles. Only the button glows; the whole row is touchable.
 */
@Composable
fun ButtonRow(label: String, action: String, modifier: Modifier = Modifier, chosen: Boolean = false, onClick: () -> Unit) {
    val src = remember { androidx.compose.foundation.interaction.MutableInteractionSource() }
    val hasFocus by src.collectIsFocusedAsState()
    val focused = hasFocus || chosen
    val pill = RoundedCornerShape(8.dp)
    Row(modifier.fillMaxWidth().clickable(interactionSource = src, indication = null, onClick = onClick)
        .heightIn(min = SettingRowHeight).padding(horizontal = 16.dp, vertical = 4.dp), verticalAlignment = Alignment.CenterVertically) {
        Text(label, Modifier.weight(1f), style = MaterialTheme.typography.titleMedium, color = MaterialTheme.colorScheme.onSurface)
        Box(Modifier.coverGlow(focused, reach = 8.dp).background(Color(0xFF1B1B20), pill).border(androidx.compose.foundation.BorderStroke(2.dp, if (focused) Color.Transparent else Color(0xFF2A2A31)), pill),
            contentAlignment = Alignment.Center) {
            Row(Modifier.alpha(0f).clearAndSetSemantics {}) {
                listOf("OFF", "ON").forEach { Text(it, Modifier.padding(horizontal = 18.dp, vertical = 8.dp), style = MaterialTheme.typography.titleSmall, maxLines = 1) }
            }
            Text(action, style = MaterialTheme.typography.titleSmall, color = Color.White, maxLines = 1)
        }
    }
}

/** The height of one Settings row. */
val SettingRowHeight = 39.dp

/**
 * One Settings row. Closed: a menu-style button (name, with [value] under it). Open: the same button becomes the header of a single
 * bordered box that holds [children] (options drawn as flat small buttons, notes as centered text).
 */
@Composable
fun SettingRow(label: String, value: String?, expanded: Boolean, onToggle: () -> Unit, dim: Boolean = false, modifier: Modifier = Modifier, children: @Composable () -> Unit) {
    FocusLine(label, modifier, right = value, marked = expanded, dim = dim, onAlt = onToggle, onClick = onToggle)
    if (expanded) CompositionLocalProvider(LocalListIndent provides 28.dp) { Column { children() } }
}

@Composable
fun Section(t: String) {
    Text(t, Modifier.padding(start = 16.dp, top = 14.dp, bottom = 2.dp),
        style = MaterialTheme.typography.labelMedium, color = MaterialTheme.colorScheme.primary)
}

@Composable
fun Note(t: String) {
    Text(t, Modifier.padding(start = 16.dp + LocalListIndent.current, end = 16.dp, top = 2.dp, bottom = 6.dp),
        style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
}

/**
 * A folder path for people: `/storage/emulated/0/_ROMS` -> `_ROMS` (the internal storage is the default place, so it is not named), `/storage/6ADF-AE4E/_ROMS/x` -> `SD Card/_ROMS/x`.
 * Every folder of the real path is kept; only the volume part is renamed or left out. Anything else keeps its own path, split the same way.
 */
fun friendlyPath(path: String): String {
    val parts = path.trim('/').split('/').filter { it.isNotEmpty() }
    if (parts.firstOrNull() == "storage" && parts.size >= 2) {
        return if (parts[1] == "emulated") parts.drop(3).joinToString("/").ifEmpty { "Internal Storage" }
        else (listOf("SD Card") + parts.drop(2)).joinToString("/")
    }
    if (parts.firstOrNull() == "sdcard") return parts.drop(1).joinToString("/").ifEmpty { "Internal Storage" }
    return parts.joinToString("/").ifEmpty { "/" }
}

/**
 * The frame of a Settings screen, the same on every platform: a list of rows with the version at the bottom (tap it, or press A, to check for an update).
 * The D-pad wraps: Down from the version goes round to the first row, Up from the first row stays put. [content] adds the rows; give [Modifier] it hands you
 * to the first row so the frame knows when the first row has the focus. [logo] is drawn above the version.
 */
@Composable
fun SettingsFrame(version: String, logo: @Composable () -> Unit, versionFocus: FocusRequester, onVersion: () -> Unit, content: androidx.compose.foundation.lazy.LazyListScope.(firstRow: Modifier) -> Unit) {
    val top = remember { FocusRequester() }
    var atTop by remember { mutableStateOf(false) }
    var onFirst by remember { mutableStateOf(false) }
    var atBottom by remember { mutableStateOf(false) }
    val list = androidx.compose.foundation.lazy.rememberLazyListState()
    val focusManager = androidx.compose.ui.platform.LocalFocusManager.current
    val scope = rememberCoroutineScope()
    LaunchedEffect(Unit) { kotlinx.coroutines.delay(80); runCatching { top.requestFocus() } }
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
        androidx.compose.foundation.lazy.LazyColumn(Modifier.weight(1f).fillMaxWidth(), state = list, contentPadding = PaddingValues(vertical = 2.dp)) {
            content(Modifier.onFocusChanged { onFirst = it.hasFocus })
        }
        VersionFooter(version, logo, Modifier.focusRequester(versionFocus).onFocusChanged { atBottom = it.isFocused }, onVersion)
    }
}

/** The version under the settings; tapping it (or A) checks for an update. */
@Composable
fun VersionFooter(version: String, logo: @Composable () -> Unit, modifier: Modifier, onCheck: () -> Unit) {
    val src = remember { androidx.compose.foundation.interaction.MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    Column(Modifier.fillMaxWidth().padding(horizontal = 16.dp, vertical = 4.dp), horizontalAlignment = Alignment.CenterHorizontally) {
        logo()      // the glowing ball, above the build number
        Text("Nebulos $version", modifier.coverGlow(focused, reach = 8.dp).clip(RoundedCornerShape(8.dp))
            .clickable(interactionSource = src, indication = null, onClick = onCheck).padding(horizontal = 16.dp, vertical = 6.dp),
            style = MaterialTheme.typography.labelMedium, color = if (focused) Color.White else MaterialTheme.colorScheme.onSurfaceVariant)
        Text("GPLv3. Embedded emulator cores keep their own licenses.", style = MaterialTheme.typography.labelSmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant, textAlign = androidx.compose.ui.text.style.TextAlign.Center)
    }
}
