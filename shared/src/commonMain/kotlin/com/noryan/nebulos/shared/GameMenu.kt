package com.noryan.nebulos.shared

import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.core.tween
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.gestures.waitForUpOrCancellation
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicText
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.Font as FontSpec
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.noryan.nebulos.api.ui.coverGlow
import nebulos.shared.generated.resources.Res
import nebulos.shared.generated.resources.nebulos_silkscreen
import org.jetbrains.compose.resources.Font

/** One extra row of the in-game menu (a setting that cycles when tapped), e.g. "Screen: TOUCH". */
class GameMenuOption(val text: String, val onClick: () -> Unit)

// The Nova's in-game menu (nebulos-api menu/MenuUi.kt + MenuStyle.kt), same colours, shapes, type and order:
// black sheet with a grey 2 dp border, plates for the rows, coverglow on the one touched, Save / Load State as a pair
// above Close Game (red, asks first). Here it grows out of the camera ring instead of sliding in from the right.
private val Plate0 = Color(0xFF0B0B0E)
private val Plate = Color(0xFF2A2A31)
private val Danger = Color(0xFFFF6B6B)
private val Label = Color(0xFFE6E6EA)
private val Dim = Color.White.copy(alpha = 0.5f)

/**
 * The menu sheet over a dimmed game. [open] shows it (the caller pauses the game while it is open); tapping outside the sheet calls [onDismiss].
 * [status] is the dim line under the rows (e.g. "State saved").
 */
@Composable
fun GameMenu(
    open: Boolean, onDismiss: () -> Unit,
    options: List<GameMenuOption>, onSave: (() -> Unit)?, onLoad: (() -> Unit)?, onCloseGame: () -> Unit, status: String = "",
) {
    val silk = FontFamily(Font(Res.font.nebulos_silkscreen))
    fun style(color: Color, size: TextUnit = 15.sp) = TextStyle(color = color, fontFamily = silk, fontSize = size)
    var confirm by remember { mutableStateOf(false) }
    LaunchedEffect(open) { if (!open) confirm = false }
    // the dimmed backdrop (the Nova's is 45% black) catches the taps outside the sheet
    AnimatedVisibility(open, enter = fadeIn(tween(120)), exit = fadeOut(tween(100))) {
        Box(Modifier.fillMaxSize().background(Color.Black.copy(alpha = 0.45f))
            .clickable(interactionSource = remember { MutableInteractionSource() }, indication = null) { onDismiss() })
    }
    // the sheet grows out of the camera ring, whose circle becomes its border
    CameraReveal(open, 16.dp, Plate) { bounds ->
        Box(Modifier.fillMaxSize().padding(16.dp), contentAlignment = Alignment.Center) {
            Column(bounds.widthIn(max = 296.dp).fillMaxWidth()
                // (a tap on the sheet itself must not reach the backdrop)
                .clickable(interactionSource = remember { MutableInteractionSource() }, indication = null) {}
                .padding(start = 16.dp, end = 16.dp, top = 16.dp, bottom = 16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                options.forEach { o -> PlateRow(o.text, style(Label), Alignment.CenterStart, o.onClick) }
                if (onSave != null || onLoad != null) Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    Box(Modifier.weight(1f)) { PlateRow("Load State", style(if (onLoad != null) Label else Dim, 13.sp), Alignment.Center, onLoad ?: {}, pair = true) }
                    Box(Modifier.weight(1f)) { PlateRow("Save State", style(if (onSave != null) Label else Dim, 13.sp), Alignment.Center, onSave ?: {}, pair = true) }
                }
                if (status.isNotEmpty()) BasicText(status, Modifier.padding(horizontal = 4.dp), style = style(Dim, 11.sp))
                PlateRow("Close Game", style(Danger), Alignment.CenterStart, { confirm = !confirm }, tail = if (confirm) "v" else "")
                if (confirm) {
                    SubRow("Yes, close game", style(Danger, 12.sp), onCloseGame)
                    SubRow("Cancel", style(Label, 12.sp)) { confirm = false }
                }
            }
        }
    }
}

/** A plate button of the menu: black plate, grey border; coverglow in place of the border while a finger is on it. */
@Composable
private fun PlateRow(text: String, style: TextStyle, align: Alignment, onClick: () -> Unit, pair: Boolean = false, tail: String = "") {
    var pressed by remember { mutableStateOf(false) }
    val shape = RoundedCornerShape(8.dp)
    Box(Modifier.fillMaxWidth().coverGlow(pressed).clip(shape).background(Plate0)
        .border(BorderStroke(2.dp, if (pressed) Color.Transparent else Plate), shape)
        .pointerInput(onClick) { awaitEachGesture { awaitFirstDown().also { pressed = true }; val up = waitForUpOrCancellation(); pressed = false; if (up != null) onClick() } }
        .padding(horizontal = if (pair) 6.dp else 12.dp, vertical = 12.dp)) {
        BasicText(text, Modifier.align(align), style = style.copy(textAlign = if (pair) TextAlign.Center else TextAlign.Start), maxLines = 2)
        if (tail.isNotEmpty()) BasicText(tail, Modifier.align(Alignment.CenterEnd), style = style.copy(color = Dim))
    }
}

/** The rows folded out under Close Game: indented, smaller, centred. */
@Composable
private fun SubRow(text: String, style: TextStyle, onClick: () -> Unit) {
    var pressed by remember { mutableStateOf(false) }
    val shape = RoundedCornerShape(8.dp)
    Box(Modifier.padding(start = 12.dp).fillMaxWidth().coverGlow(pressed).clip(shape).background(Plate0)
        .border(BorderStroke(2.dp, if (pressed) Color.Transparent else Plate), shape)
        .pointerInput(onClick) { awaitEachGesture { awaitFirstDown().also { pressed = true }; val up = waitForUpOrCancellation(); pressed = false; if (up != null) onClick() } }
        .padding(horizontal = 12.dp, vertical = 9.dp), contentAlignment = Alignment.Center) {
        BasicText(text, style = style.copy(textAlign = TextAlign.Center), maxLines = 1)
    }
}
