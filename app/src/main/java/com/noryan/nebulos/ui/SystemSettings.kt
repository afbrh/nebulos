package com.noryan.nebulos.ui

import android.app.Activity
import android.content.Context
import android.content.ContextWrapper
import android.content.Intent
import android.provider.Settings
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import com.noryan.nebulos.system.BluetoothControl
import com.noryan.nebulos.system.Kiosk
import com.noryan.nebulos.system.SelfUpdate
import com.noryan.nebulos.system.WifiControl
import com.noryan.nebulos.ui.components.FocusLine
import com.noryan.nebulos.ui.components.LocalListIndent

/** Settings > SYSTEM: Wi-Fi, Bluetooth and kiosk mode, as rows that fold down in place (no pop-ups), like the other settings. */

private tailrec fun Context.activity(): Activity? = when (this) { is Activity -> this; is ContextWrapper -> baseContext.activity(); else -> null }

private fun openAndroid(ctx: Context, action: String) {
    runCatching { ctx.startActivity(Intent(action).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) }
}

/** One line of text to type: a plain bar under its row, its hint shown while empty. */
@Composable
private fun TextEntry(value: String, onChange: (String) -> Unit, hint: String, onDone: () -> Unit) {
    Box(Modifier.fillMaxWidth().padding(start = 16.dp + LocalListIndent.current, end = 16.dp, top = 4.dp, bottom = 4.dp).background(Color(0xFF1B1B20)).padding(10.dp)) {
        if (value.isEmpty()) Text(hint, style = MaterialTheme.typography.titleSmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
        BasicTextField(value, onChange, singleLine = true, textStyle = MaterialTheme.typography.titleSmall.copy(color = MaterialTheme.colorScheme.onSurface),
            cursorBrush = SolidColor(MaterialTheme.colorScheme.primary),
            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Password, imeAction = ImeAction.Done), keyboardActions = KeyboardActions(onDone = { onDone() }),
            modifier = Modifier.fillMaxWidth())
    }
}

@Composable
internal fun WifiSettings(expanded: Boolean, onToggle: () -> Unit) {
    val ctx = LocalContext.current
    var tick by remember { mutableIntStateOf(0) }
    var scanKey by remember { mutableIntStateOf(0) }
    val owner = remember(tick) { Kiosk.isOwner(ctx) }
    val on = remember(tick) { WifiControl.enabled(ctx) }
    val current = remember(tick) { WifiControl.currentSsid(ctx) }
    var nets by remember { mutableStateOf(emptyList<WifiControl.Net>()) }
    var picked by remember { mutableStateOf<String?>(null) }
    var password by remember { mutableStateOf("") }
    var message by remember { mutableStateOf("") }
    DisposableEffect(expanded, on, scanKey) {
        val stop = if (expanded && on && owner) WifiControl.scan(ctx) { nets = WifiControl.results(ctx); tick++ } else ({})
        onDispose { stop() }
    }
    // The radio takes a moment to change state: look again every second while the row is open.
    LaunchedEffect(expanded) { while (expanded) { kotlinx.coroutines.delay(1000); tick++ } }
    fun connect(n: WifiControl.Net) {
        message = WifiControl.connect(ctx, n, password) ?: "CONNECTING TO ${n.ssid} ..."
        if (message.startsWith("CONNECTING")) { picked = null; password = "" }
    }
    SettingRow("WI-FI", if (!on) "OFF" else current ?: "NOT CONNECTED", expanded, onToggle) {
        if (!owner) {
            Note("Kiosk mode lets Nebulos manage Wi-Fi itself. Until then, use Android's own screen.")
            FocusLine("OPEN ANDROID WI-FI SETTINGS") { openAndroid(ctx, Settings.ACTION_WIFI_SETTINGS) }
        } else {
            FocusLine(if (on) "TURN WI-FI OFF" else "TURN WI-FI ON") { WifiControl.setEnabled(ctx, !on); tick++ }
            if (on) {
                FocusLine("SCAN AGAIN") { scanKey++ }
                if (nets.isEmpty()) Note("LOOKING FOR NETWORKS ...")
                nets.take(12).forEach { n ->
                    FocusLine(n.ssid, right = if (n.connected) "CONNECTED" else "|".repeat(n.level.coerceIn(1, 4)) + if (n.security != WifiControl.Security.OPEN) " LOCKED" else "") {
                        picked = if (picked == n.ssid) null else n.ssid; password = ""; message = ""
                        if (picked == n.ssid && n.security == WifiControl.Security.OPEN && !n.connected) connect(n)
                    }
                    if (picked == n.ssid) {
                        if (n.connected) FocusLine("FORGET THIS NETWORK") { WifiControl.forget(ctx, n.ssid); picked = null; tick++ }
                        else if (n.security != WifiControl.Security.OPEN) {
                            TextEntry(password, { password = it }, "PASSWORD", onDone = { connect(n) })
                            FocusLine("CONNECT") { connect(n) }
                        }
                    }
                }
            }
            if (message.isNotEmpty()) Note(message)
        }
    }
}

@Composable
internal fun BluetoothSettings(expanded: Boolean, onToggle: () -> Unit) {
    val ctx = LocalContext.current
    var tick by remember { mutableIntStateOf(0) }
    val owner = remember(tick) { Kiosk.isOwner(ctx) }
    val allowed = remember(tick) { owner || ctx.checkSelfPermission("android.permission.BLUETOOTH_CONNECT") == android.content.pm.PackageManager.PERMISSION_GRANTED }
    val available = remember { BluetoothControl.available(ctx) }
    val on = remember(tick) { BluetoothControl.enabled(ctx) }
    val paired = remember(tick, expanded) { if (allowed && on) BluetoothControl.paired(ctx) else emptyList() }
    var scanning by remember { mutableStateOf(false) }
    val found = remember { mutableStateListOf<BluetoothControl.Dev>() }
    var picked by remember { mutableStateOf<String?>(null) }
    var message by remember { mutableStateOf("") }
    DisposableEffect(expanded, scanning) {
        val stop = if (expanded && scanning && allowed && on) BluetoothControl.scan(ctx,
            onFound = { d -> if (found.none { it.address == d.address }) found.add(d) }, onDone = { scanning = false; tick++ }) else ({})
        onDispose { stop() }
    }
    // After a pairing question the list of paired devices changes: look again every couple of seconds while the row is open.
    LaunchedEffect(expanded) { while (expanded) { kotlinx.coroutines.delay(2500); tick++ } }
    val value = when { !available -> "NOT FOUND"; !on -> "OFF"; paired.any { it.connected } -> paired.first { it.connected }.name; else -> "${paired.size} PAIRED" }
    SettingRow("BLUETOOTH", value, expanded, onToggle) {
        if (!available) Note("This device has no Bluetooth.")
        else if (!allowed) {
            Note("Kiosk mode lets Nebulos manage Bluetooth itself. Until then, use Android's own screen.")
            FocusLine("OPEN ANDROID BLUETOOTH SETTINGS") { openAndroid(ctx, Settings.ACTION_BLUETOOTH_SETTINGS) }
        } else if (!on) {
            FocusLine("TURN BLUETOOTH ON") { BluetoothControl.askToEnable(ctx) }
        } else {
            paired.forEach { d ->
                FocusLine(d.name, right = if (d.connected) "CONNECTED" else "PAIRED") { picked = if (picked == d.address) null else d.address; message = "" }
                if (picked == d.address) FocusLine("FORGET THIS DEVICE") { BluetoothControl.forget(ctx, d.address); picked = null; tick++ }
            }
            if (paired.isEmpty()) Note("NO PAIRED DEVICES")
            FocusLine(if (scanning) "SCANNING ... (TAP TO STOP)" else "SCAN FOR NEW DEVICES") { if (scanning) scanning = false else { found.clear(); scanning = true; message = "" } }
            found.forEach { d ->
                FocusLine(d.name, right = "PAIR") { message = if (BluetoothControl.pair(ctx, d.address)) "PAIRING WITH ${d.name} ... PUT IT IN PAIRING MODE" else "COULD NOT START PAIRING"; found.remove(d) }
            }
            if (message.isNotEmpty()) Note(message)
        }
    }
}

@Composable
internal fun KioskSettings(expanded: Boolean, onToggle: () -> Unit) {
    val ctx = LocalContext.current
    var tick by remember { mutableIntStateOf(0) }
    val owner = remember(tick) { Kiosk.isOwner(ctx) }
    var confirm by remember { mutableStateOf(false) }
    SettingRow("KIOSK MODE", if (owner) "ON" else "OFF", expanded, onToggle) {
        if (owner) {
            Note("Nebulos is the only screen: no Android status bar, navigation bar or launcher. Hold the power button for restart and shut down.")
            FocusLine("OPEN ANDROID SETTINGS") { openAndroid(ctx, Settings.ACTION_SETTINGS) }
            FocusLine(if (confirm) "PRESS AGAIN TO EXIT KIOSK MODE" else "EXIT KIOSK MODE", tint = Color(0xFFFF6B4A).takeIf { confirm }) {
                if (!confirm) confirm = true else { ctx.activity()?.let { Kiosk.exit(it) }; confirm = false; tick++ }
            }
        } else {
            Note("Not set up. Accreator turns it on when it installs Nebulos on a device that has no accounts, or run once from a computer: ${Kiosk.SETUP_COMMAND}")
        }
    }
}

@Composable
internal fun UpdateSettings(expanded: Boolean, onToggle: () -> Unit) {
    val ctx = LocalContext.current
    var tick by remember { mutableIntStateOf(0) }
    val pending = remember(tick, expanded) { SelfUpdate.pending(ctx) }
    var message by remember { mutableStateOf<String?>(null) }
    SettingRow("SOFTWARE UPDATE", if (pending != null) "VERSION ${pending.versionName} READY" else "UP TO DATE", expanded, onToggle) {
        if (pending != null) {
            Note("A newer Nebulos (version ${pending.versionName}, ${pending.bytes / 1_000_000} MB) was sent from Accreator. Installing restarts Nebulos; games, saves and settings stay.")
            FocusLine("INSTALL VERSION ${pending.versionName}") { message = SelfUpdate.install(ctx) ?: "INSTALLING ... NEBULOS RESTARTS WHEN DONE" }
        } else {
            Note("Nothing waiting. In Accreator press \"Send update\" (or just Sync) and a newer Nebulos shows up here.")
        }
        message?.let { Note(it) }
    }
}
