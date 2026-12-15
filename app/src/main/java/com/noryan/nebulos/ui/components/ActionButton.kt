package com.noryan.nebulos.ui.components

import com.noryan.nebulos.api.ui.coverGlow
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.combinedClickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsFocusedAsState
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.defaultMinSize
import androidx.compose.foundation.layout.size
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.input.key.Key
import androidx.compose.ui.input.key.KeyEventType
import androidx.compose.ui.input.key.key
import androidx.compose.ui.input.key.onKeyEvent
import androidx.compose.ui.input.key.type
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.role
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.scale
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp

/**
 * A call-to-action that reads as a button: black plate with white text, a border, and a "PRESS A" hint.
 * Focused = the cover glow and a slight grow.
 */
@Composable@OptIn(androidx.compose.foundation.ExperimentalFoundationApi::class)

fun ActionButton(text: String, modifier: Modifier = Modifier, hint: String? = "PRESS A", onClick: () -> Unit) {
    val src = remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    Column(horizontalAlignment = Alignment.CenterHorizontally) {
        Row(
            modifier = modifier
                .scale(if (focused) 1.04f else 1f)
                .coverGlow(focused)
                .clip(RoundedCornerShape(8.dp))
                .background(Color(0xFF0B0B0E))
                .border(BorderStroke(2.dp, if (focused) Color.Transparent else Color(0xFF2A2A31)), RoundedCornerShape(8.dp))
                .combinedClickable(interactionSource = src, indication = null, onClick = onClick)
                .padding(horizontal = 28.dp, vertical = 16.dp),
            horizontalArrangement = Arrangement.Center,
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Text(text, style = MaterialTheme.typography.headlineSmall, color = Color.White, textAlign = TextAlign.Center, maxLines = 1)
        }
        if (hint != null) {
            Spacer(Modifier.height(8.dp))
            Text(hint, style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
        }
    }
}

private fun tabBorder(selected: Boolean, focused: Boolean) = if (focused || selected) Color.Transparent else Color(0xFF2A2A31)

/** X / Y / Menu (key up) on the focused element, or a long press: the controller's "options" gesture. */
private fun Modifier.altKeys(onAlt: (() -> Unit)?): Modifier = if (onAlt == null) this else onKeyEvent { e ->
    if (e.type == KeyEventType.KeyUp && (e.key == Key.ButtonX || e.key == Key.ButtonY || e.key == Key.Menu)) { onAlt(); true } else false
}

/**
 * Top-bar tab as a button: a mostly-black plate with a faint border. The selected tab and the focused one are in
 * coverglow; the focused one is also underlined.
 * [onAlt] = X / Y / Menu on the focused tab; [onLongPress] = a touch long press (defaults to [onAlt]).
 */
@OptIn(androidx.compose.foundation.ExperimentalFoundationApi::class)
@Composable
fun TabButton(text: String, selected: Boolean, modifier: Modifier = Modifier, onAlt: (() -> Unit)? = null, onLongPress: (() -> Unit)? = onAlt, onClick: () -> Unit) {
    val src = remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val label = if (selected || focused) Color.White else Color(0xFFE6E6EA)
    Row(
        modifier = modifier
            .coverGlow(focused || selected)
            .clip(RoundedCornerShape(8.dp))
            .background(Color(0xFF0B0B0E))
            .border(BorderStroke(if (focused) 3.dp else 2.dp, tabBorder(selected, focused)), RoundedCornerShape(8.dp))
            .altKeys(onAlt)
            .combinedClickable(interactionSource = src, indication = null, onClick = onClick, onLongClick = onLongPress)
            .padding(horizontal = 14.dp, vertical = 6.dp),
        horizontalArrangement = Arrangement.Center,
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Text(text, style = MaterialTheme.typography.titleMedium.copy(textDecoration = if (focused) androidx.compose.ui.text.style.TextDecoration.Underline else androidx.compose.ui.text.style.TextDecoration.None), color = label, textAlign = TextAlign.Center, maxLines = 1, softWrap = false,
            overflow = TextOverflow.Ellipsis, modifier = Modifier.weight(1f, fill = false))
    }
}

/** Pixel art for the small header buttons: '#' = lit cell. Drawn as crisp squares (no antialiased curves, no assets). */
object PixelIcons {
    val GEAR = listOf(
        "....###....",
        ".##.###.##.",
        ".#########.",
        "..#######..",
        "#####.#####",
        "####...####",
        "#####.#####",
        "..#######..",
        ".#########.",
        ".##.###.##.",
        "....###....",
    )
    val PLUS = listOf(
        "...###...", "...###...", "...###...",
        "#########", "#########", "#########",
        "...###...", "...###...", "...###...",
)
}

/**
 * A pixel icon with no plate or border (the settings gear). The glyph is drawn at the tab-label font size so it reads as
 * part of the text line; a 40 dp touch target is kept. Off-white when idle, the cover glow on controller focus.
 */
@OptIn(androidx.compose.foundation.ExperimentalFoundationApi::class)
@Composable
fun PixelIconButton(icon: List<String>, selected: Boolean, description: String, modifier: Modifier = Modifier, onClick: () -> Unit) {
    val src = remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val ink = if (selected || focused) Color.White else Color(0xFFE6E6EA)
    val glyph = with(androidx.compose.ui.platform.LocalDensity.current) { MaterialTheme.typography.titleMedium.fontSize.toDp() }
    Box(
        modifier = modifier
            .defaultMinSize(minWidth = 40.dp, minHeight = 40.dp)
            .coverGlow(focused, inset = 4.dp, reach = 6.dp)
            .semantics { contentDescription = description; role = Role.Button }
            .combinedClickable(interactionSource = src, indication = null, onClick = onClick),
        contentAlignment = Alignment.Center,
    ) {
        Canvas(Modifier.size(glyph)) {
            val n = icon.size
            val cell = kotlin.math.floor(this.size.minDimension / n).coerceAtLeast(1f)
            val ox = kotlin.math.floor((this.size.width - cell * n) / 2f); val oy = kotlin.math.floor((this.size.height - cell * n) / 2f)
            icon.forEachIndexed { y, row -> row.forEachIndexed { x, c ->
                if (c == '#') drawRect(ink, Offset(ox + x * cell, oy + y * cell), Size(cell, cell))
            } }
        }
    }
}

/**
 * A plain text control with no plate or border (the "+" next to the tabs). Normal tab-label text size; controller focus
 * shows as the cover glow. Keeps a 40 dp touch target.
 */
@OptIn(androidx.compose.foundation.ExperimentalFoundationApi::class)
@Composable
fun PlainTextButton(text: String, selected: Boolean, description: String, modifier: Modifier = Modifier, onClick: () -> Unit) {
    val src = remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val ink = if (selected || focused) Color.White else Color(0xFFE6E6EA)
    Box(
        modifier = modifier
            .defaultMinSize(minWidth = 40.dp, minHeight = 40.dp)
            .coverGlow(focused, inset = 4.dp, reach = 6.dp)
            .semantics { contentDescription = description; role = Role.Button }
            .combinedClickable(interactionSource = src, indication = null, onClick = onClick),
        contentAlignment = Alignment.Center,
    ) {
        Text(text, style = MaterialTheme.typography.titleMedium, color = ink, maxLines = 1, softWrap = false)
    }
}


/**
 * Extra left indent for the lines (and notes) of a fold-down list: the options under an open Settings row. [FocusLine] and
 * [com.noryan.nebulos.ui.Note] read it, so the children of a row line up under it without each one passing an indent.
 */
val LocalListIndent = androidx.compose.runtime.compositionLocalOf { 0.dp }

/**
 * A button styled like the in-game menu's: black plate + faint border, white text, the cover glow when focused.
 * [selected] (a chosen value in a list) is in coverglow too; the focused button is also underlined. Text is
 * centered; [sub] adds a smaller second line (a row's current value). [onAlt] = X / Y / Menu / long press.
 */
@OptIn(androidx.compose.foundation.ExperimentalFoundationApi::class)
@Composable
fun OptionButton(
    text: String, modifier: Modifier = Modifier, selected: Boolean = false, small: Boolean = false, flat: Boolean = false,
    sub: String? = null, dim: Boolean = false, onAlt: (() -> Unit)? = null, onClick: () -> Unit,
) {
    val src = remember { MutableInteractionSource() }
    val focused by src.collectIsFocusedAsState()
    val shape = RoundedCornerShape(8.dp)
    val alpha = if (dim && !focused) 0.45f else 1f
    val label = (if (focused || selected) Color.White else Color(0xFFE6E6EA)).copy(alpha = alpha)
    val subInk = Color(0xFF8A8A93).copy(alpha = alpha)
    Box(
        modifier = modifier
            .fillMaxWidth()
            .coverGlow(focused || selected)
            .clip(shape)
            .background(if (flat) Color.Transparent else Color(0xFF0B0B0E))
            .border(BorderStroke(2.dp,
                if (focused || selected || flat) Color.Transparent else Color(0xFF2A2A31)), shape)
            .altKeys(onAlt)
            .combinedClickable(interactionSource = src, indication = null, onClick = onClick, onLongClick = onAlt)
            .padding(horizontal = 12.dp, vertical = if (small) 8.dp else 11.dp),
        contentAlignment = Alignment.Center,
    ) {
        Column(horizontalAlignment = Alignment.CenterHorizontally) {
            val ta = TextAlign.Center
            Text(text, style = (if (small) MaterialTheme.typography.labelLarge else MaterialTheme.typography.titleSmall).copy(textDecoration = if (focused) androidx.compose.ui.text.style.TextDecoration.Underline else androidx.compose.ui.text.style.TextDecoration.None), color = label,
                textAlign = ta, maxLines = 2, overflow = TextOverflow.Ellipsis)
            if (!sub.isNullOrEmpty()) Text(sub, style = MaterialTheme.typography.labelSmall, color = subInk, textAlign = ta, maxLines = 2, overflow = TextOverflow.Ellipsis)
        }
    }
}

/**
 * A sub-menu under an [OptionButton]: a bordered, slightly inset panel whose entries are flat [OptionButton]s
 * (glowing when focused), so it reads as a menu that opened from the button above.
 */
@Composable
fun SubMenu(content: @Composable () -> Unit) {
    val shape = RoundedCornerShape(10.dp)
    Column(
        Modifier.fillMaxWidth().padding(horizontal = 14.dp).clip(shape).background(Color(0xFF050507))
            .border(BorderStroke(2.dp, Color(0xFF2A2A31)), shape).padding(6.dp),
        verticalArrangement = Arrangement.spacedBy(2.dp),
    ) { content() }
}


/**
 * The expanded form of a button: ONE bordered box that holds the current value as its header (press it to close) and,
 * under a divider, the other choices as flat [OptionButton]s.
 */
@Composable
fun ExpandBox(header: @Composable () -> Unit, content: @Composable () -> Unit) {
    val shape = RoundedCornerShape(8.dp)
    Column(
        Modifier.fillMaxWidth().clip(shape).background(Color(0xFF0B0B0E)).border(BorderStroke(2.dp, Color(0xFF2A2A31)), shape).padding(4.dp),
        verticalArrangement = Arrangement.spacedBy(2.dp),
    ) {
        header()
        Box(Modifier.fillMaxWidth().padding(horizontal = 8.dp, vertical = 2.dp).height(2.dp).background(Color(0xFF2A2A31)))
        content()
    }
}
