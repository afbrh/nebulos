package com.noryan.nebulos.api.ui

import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.Alignment
import androidx.compose.foundation.text.BasicText
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.background
import androidx.compose.foundation.Canvas
import android.content.Intent
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.size
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp

/**
 * The header of Settings and of the in-game menu: the time on the left, the network and the battery on the right, over a
 * rule. It is drawn like the controls under it: the caller's pixel font, white, grey rounded outlines.
 */
@Composable
fun StatusHeader(font: FontFamily, fontSize: TextUnit, modifier: Modifier = Modifier) {
    val ctx = LocalContext.current
    var pct by remember { mutableStateOf<Int?>(null) }
    var charging by remember { mutableStateOf(false) }
    DisposableEffect(ctx) {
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
    var time by remember { mutableStateOf(clockText()) }
    DisposableEffect(ctx) {
        val rx = object : android.content.BroadcastReceiver() { override fun onReceive(c: android.content.Context?, i: Intent?) { time = clockText() } }
        val f = android.content.IntentFilter().apply { addAction(Intent.ACTION_TIME_TICK); addAction(Intent.ACTION_TIME_CHANGED); addAction(Intent.ACTION_TIMEZONE_CHANGED) }
        ctx.registerReceiver(rx, f)
        time = clockText()
        onDispose { runCatching { ctx.unregisterReceiver(rx) } }
    }
    // Network: 0 = offline, -1 = wired, 1..4 = Wi-Fi level (4 when the signal level is not reported).
    var net by remember { mutableStateOf(0) }
    DisposableEffect(ctx) {
        val cm = ctx.getSystemService(android.net.ConnectivityManager::class.java)
        val cb = object : android.net.ConnectivityManager.NetworkCallback() {
            override fun onCapabilitiesChanged(n: android.net.Network, c: android.net.NetworkCapabilities) {
                net = when {
                    c.hasTransport(android.net.NetworkCapabilities.TRANSPORT_ETHERNET) -> -1
                    c.hasTransport(android.net.NetworkCapabilities.TRANSPORT_WIFI) -> {
                        val rssi = c.signalStrength
                        if (rssi == Int.MIN_VALUE || rssi == 0) 4 else android.net.wifi.WifiManager.calculateSignalLevel(rssi, 4).coerceIn(0, 3) + 1
                    }
                    else -> 4
                }
            }
            override fun onLost(n: android.net.Network) { net = 0 }
        }
        runCatching { cm.registerDefaultNetworkCallback(cb) }
        onDispose { runCatching { cm.unregisterNetworkCallback(cb) } }
    }
    val text = TextStyle(color = Color.White, fontFamily = font, fontSize = fontSize)
    Column(modifier.fillMaxWidth()) {
        Row(Modifier.fillMaxWidth().height(22.dp), verticalAlignment = Alignment.CenterVertically) {
            BasicText(time, style = text, maxLines = 1)
            Spacer(Modifier.weight(1f))
            SignalBars(net)
            pct?.let { p ->
                Spacer(Modifier.width(12.dp))
                BasicText("$p%", style = text, maxLines = 1)
                Spacer(Modifier.width(6.dp))
                Battery(p, charging)
            }
        }
        Spacer(Modifier.height(5.dp))
        Box(Modifier.fillMaxWidth().height(2.dp).background(Outline, RoundedCornerShape(1.dp)))
    }
}

private val Outline = Color(0xFF2A2A31)
private val Muted = Color(0xFF8A8A93)

/** Four rounded bars, lit from the left by signal strength; none when offline. [net]: 0 offline, -1 cable (all four), 1..4 Wi-Fi level. */
@Composable
private fun SignalBars(net: Int) {
    val lit = if (net == -1) 4 else net.coerceIn(0, 4)
    Canvas(Modifier.size(22.dp, 14.dp)) {
        val w = 4.dp.toPx(); val gap = 2.dp.toPx()
        for (k in 0..3) {
            val h = size.height * (k + 2) / 5f
            drawRoundRect(if (k < lit) Color.White else Outline, Offset(k * (w + gap), size.height - h), Size(w, h), CornerRadius(1.5.dp.toPx()))
        }
    }
}

/** A rounded outline filled by charge: green while charging, red when low. */
@Composable
private fun Battery(pct: Int, charging: Boolean) {
    val fill = when { charging -> Color(0xFF6BE675); pct <= 15 -> Color(0xFFFF6B6B); else -> Color.White }
    Canvas(Modifier.size(30.dp, 14.dp)) {
        val line = 2.dp.toPx(); val nub = 3.dp.toPx()
        val body = size.width - nub
        drawRoundRect(Muted, Offset(line / 2, line / 2), Size(body - line, size.height - line), CornerRadius(4.dp.toPx()), style = Stroke(line))
        drawRoundRect(Muted, Offset(body, size.height * 0.3f), Size(nub, size.height * 0.4f), CornerRadius(1.dp.toPx()))
        val inset = line + 1.5.dp.toPx()
        val w = (body - 2 * inset) * pct.coerceIn(0, 100) / 100f
        if (w > 0f) drawRoundRect(fill, Offset(inset, inset), Size(w, size.height - 2 * inset), CornerRadius(1.5.dp.toPx()))
    }
}

private fun clockText(): String = java.text.SimpleDateFormat("HH:mm", java.util.Locale.US).format(java.util.Date())   // 24-hour, whatever the system setting says
