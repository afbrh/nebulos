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
internal fun KioskSettings() {
    val ctx = LocalContext.current
    var tick by remember { mutableIntStateOf(0) }
    val owner = remember(tick) { Kiosk.isOwner(ctx) }
    var confirm by remember { mutableStateOf(false) }
    // An OFF/ON switch like the other two-value settings. OFF asks for a second press; ON cannot be set here (a computer sets it up).
    SegmentedRow("KIOSK MODE", listOf("OFF", "ON"), if (owner) 1 else 0) { v ->
        if (v == 0 && owner) { if (!confirm) confirm = true else { ctx.activity()?.let { Kiosk.exit(it) }; confirm = false; tick++ } }
        else if (v == 1 && !owner) confirm = true
        else confirm = false
    }
    if (confirm && owner) Note("PRESS OFF AGAIN TO LEAVE KIOSK MODE. THE ANDROID SCREENS COME BACK.")
    else if (confirm) Note("KIOSK MODE IS SET UP FROM A COMPUTER: ACCRETOR DOES IT WHEN IT INSTALLS NEBULOS ON A DEVICE WITH NO ACCOUNTS. OR RUN: ${Kiosk.SETUP_COMMAND}")
    if (owner) {
        DeviceControls()
        FocusLine("OPEN ANDROID SETTINGS") { openAndroid(ctx, Settings.ACTION_SETTINGS) }
    }
}

/** Kiosk mode hides Android's own settings, so Nebulos carries the three it needs: screen brightness, media volume and the screen's refresh rate (60 / 120 Hz). */
@Composable
private fun DeviceControls() {
    val ctx = LocalContext.current
    val steps = listOf(10, 25, 50, 75, 100)
    fun nearest(pct: Int, list: List<Int>) = list.indices.minByOrNull { kotlin.math.abs(list[it] - pct) } ?: 0
    val cr = ctx.contentResolver
    // Brightness (the manual level 0..255; auto-brightness is switched off so the level sticks)
    var bright by remember { mutableIntStateOf(nearest(runCatching { Settings.System.getInt(cr, Settings.System.SCREEN_BRIGHTNESS) }.getOrDefault(128) * 100 / 255, steps)) }
    SegmentedRow("BRIGHTNESS", steps.map { "$it" }, bright) { i ->
        bright = i
        runCatching {
            Settings.System.putInt(cr, Settings.System.SCREEN_BRIGHTNESS_MODE, Settings.System.SCREEN_BRIGHTNESS_MODE_MANUAL)
            Settings.System.putInt(cr, Settings.System.SCREEN_BRIGHTNESS, (steps[i] * 255 / 100).coerceAtLeast(8))
        }
    }
    // Media volume (the stream games play on)
    val am = remember { ctx.getSystemService(Context.AUDIO_SERVICE) as android.media.AudioManager }
    val vsteps = listOf(0, 25, 50, 75, 100)
    val vmax = am.getStreamMaxVolume(android.media.AudioManager.STREAM_MUSIC).coerceAtLeast(1)
    var vol by remember { mutableIntStateOf(nearest(am.getStreamVolume(android.media.AudioManager.STREAM_MUSIC) * 100 / vmax, vsteps)) }
    SegmentedRow("VOLUME", vsteps.map { if (it == 0) "MUTE" else "$it" }, vol) { i ->
        vol = i
        runCatching { am.setStreamVolume(android.media.AudioManager.STREAM_MUSIC, (vsteps[i] * vmax + 50) / 100, 0) }
    }
    // Refresh rate: the system-wide floor and ceiling are pinned to the chosen rate (games included); this screen switches at once too.
    val display = ctx.activity()?.display ?: ctx.getSystemService(android.hardware.display.DisplayManager::class.java).getDisplay(0)
    val modes = remember { display.supportedModes.map { it.refreshRate.toInt() }.distinct().filter { it in listOf(60, 120) }.sorted() }
    if (modes.size > 1) {
        var hz by remember { mutableIntStateOf(if (display.refreshRate > 90f) 1 else 0) }
        SegmentedRow("REFRESH RATE", listOf("60 HZ", "120 HZ"), hz) { i ->
            hz = i
            val rate = if (i == 1) 120f else 60f
            // On this Android the two keys live in the secure table (needs WRITE_SECURE_SETTINGS: adb pm grant, which Accreator does at install); older builds keep them in System.
            runCatching {
                Settings.Secure.putFloat(cr, "min_refresh_rate", rate); Settings.Secure.putFloat(cr, "peak_refresh_rate", rate)
            }.recoverCatching {
                Settings.System.putFloat(cr, "min_refresh_rate", rate); Settings.System.putFloat(cr, "peak_refresh_rate", rate)
            }.onFailure { android.util.Log.w("Nebulos", "refresh rate setting not written: $it") }
            ctx.activity()?.let { a ->
                val mode = display.supportedModes.firstOrNull { kotlin.math.abs(it.refreshRate - rate) < 1f && it.physicalWidth == display.mode.physicalWidth }
                a.window.attributes = a.window.attributes.also { it.preferredDisplayModeId = mode?.modeId ?: 0; it.preferredRefreshRate = rate }
            }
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
