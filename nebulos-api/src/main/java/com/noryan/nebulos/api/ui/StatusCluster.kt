package com.noryan.nebulos.api.ui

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
import androidx.compose.ui.text.drawText
import androidx.compose.ui.text.rememberTextMeasurer
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

/** The time, the network and the battery, shown at the top centre of Settings and of the in-game menu. */
@Composable
fun StatusCluster() {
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
    pct?.let { p -> StatusBadge(p, time, charging, net, Color(0xFFD9DCEA), Color.White) }
}

private fun clockText(): String = java.text.SimpleDateFormat("HH:mm", java.util.Locale.US).format(java.util.Date())   // 24-hour, whatever the system setting says

/**
 * The status cluster, a single row: the time, four network dots, the battery line. Battery: the line has the percentage set into its middle and is lit from the left by charge.
 * Network: the dots are lit from the left by signal strength; none when offline. [net]: 0 offline, -1 cable (all four lit), 1..4 Wi-Fi level.
 */
@Composable
private fun StatusBadge(pct: Int, time: String, charging: Boolean, net: Int, color: Color, accent: Color) {
    val lit = if (net == -1) 4 else net.coerceIn(0, 4)
    val batteryColor = when { charging -> Color(0xFF6BE675); pct <= 15 -> Color(0xFFFF6B6B); else -> accent }
    val text = androidx.compose.ui.text.TextStyle(fontFamily = androidx.compose.ui.text.font.FontFamily.SansSerif, fontWeight = androidx.compose.ui.text.font.FontWeight.SemiBold, fontSize = 10.sp, lineHeight = 12.sp, letterSpacing = 0.sp, color = Color.White)
    val measurer = rememberTextMeasurer()
    val number = measurer.measure("$pct", text, maxLines = 1, softWrap = false)
    val clock = measurer.measure(time, text, maxLines = 1, softWrap = false)
    val density = androidx.compose.ui.platform.LocalDensity.current
    val wide = with(density) { clock.size.width.toDp() } + 90.dp        // the time, 8 dp, the dots (25 dp), 7 dp, the line (50 dp)
    androidx.compose.foundation.Canvas(Modifier.size(wide, with(density) { number.size.height.toDp() })) {
        val stroke = 3.dp.toPx()
        val half = stroke / 2f
        val y = number.size.height / 2f                                    // the number's top is the badge's top
        val width = 50.dp.toPx()                                           // the battery line, caps included
        val farX = size.width - width + half
        val nearX = size.width - half
        val cap = androidx.compose.ui.graphics.StrokeCap.Round
        val dim = color.copy(alpha = 0.22f)
        val run = (nearX - farX - number.size.width - 8.dp.toPx()) / 2f    // the line on each side of the number
        // The lit length is shared by the two visible pieces, in order, so the number's gap does not swallow any charge.
        var len = 2f * run * pct.coerceIn(0, 100) / 100f
        for (x in floatArrayOf(farX, nearX - run)) {
            drawLine(dim, androidx.compose.ui.geometry.Offset(x, y), androidx.compose.ui.geometry.Offset(x + run, y), stroke, cap)
            val on = minOf(len, run)
            if (on > 0f) drawLine(batteryColor, androidx.compose.ui.geometry.Offset(x, y), androidx.compose.ui.geometry.Offset(x + on, y), stroke, cap)
            len -= run
        }
        drawText(number, topLeft = androidx.compose.ui.geometry.Offset((farX + nearX - number.size.width) / 2f, 0f))
        drawText(clock, topLeft = androidx.compose.ui.geometry.Offset(0f, 0f))
        val r = 2.dp.toPx()
        val dots = clock.size.width + 8.dp.toPx()
        for (k in 0..3) drawCircle(if (k < lit) accent else dim, r, androidx.compose.ui.geometry.Offset(dots + r + k * 7.dp.toPx(), y))
    }
}
