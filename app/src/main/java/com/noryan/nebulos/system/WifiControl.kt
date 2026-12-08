package com.noryan.nebulos.system

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.net.wifi.ScanResult
import android.net.wifi.WifiConfiguration
import android.net.wifi.WifiManager

/** Wi-Fi from inside Nebulos. Scanning needs the location permission; connecting uses the device-owner-only network calls (see [Kiosk]). */
@Suppress("DEPRECATION")
object WifiControl {
    enum class Security { OPEN, WPA, SAE, ENTERPRISE, WEP }
    data class Net(val ssid: String, val level: Int, val security: Security, val connected: Boolean)

    private fun wm(ctx: Context) = ctx.applicationContext.getSystemService(WifiManager::class.java)

    fun enabled(ctx: Context): Boolean = runCatching { wm(ctx).isWifiEnabled }.getOrDefault(false)
    fun setEnabled(ctx: Context, on: Boolean): Boolean = runCatching { wm(ctx).setWifiEnabled(on) }.getOrDefault(false)

    fun currentSsid(ctx: Context): String? = runCatching {
        wm(ctx).connectionInfo?.ssid?.trim('"')?.takeIf { it.isNotBlank() && it != WifiManager.UNKNOWN_SSID }
    }.getOrNull()

    private fun securityOf(caps: String): Security = when {
        "EAP" in caps -> Security.ENTERPRISE
        "SAE" in caps -> Security.SAE
        "WEP" in caps -> Security.WEP
        "PSK" in caps -> Security.WPA
        else -> Security.OPEN
    }

    /** The networks in range, strongest first, one per name. */
    fun results(ctx: Context): List<Net> {
        val cur = currentSsid(ctx)
        return runCatching { wm(ctx).scanResults }.getOrDefault(emptyList<ScanResult>())
            .filter { it.SSID.isNotBlank() }
            .groupBy { it.SSID }
            .map { (ssid, list) -> list.maxBy { it.level }.let { Net(ssid, WifiManager.calculateSignalLevel(it.level, 5), securityOf(it.capabilities), ssid == cur) } }
            .sortedWith(compareByDescending<Net> { it.connected }.thenByDescending { it.level })
    }

    /** Starts a scan and calls [onUpdate] now and whenever new results come in. Returns what to call to stop listening. */
    fun scan(ctx: Context, onUpdate: () -> Unit): () -> Unit {
        val app = ctx.applicationContext
        val rx = object : BroadcastReceiver() { override fun onReceive(c: Context?, i: Intent?) = onUpdate() }
        app.registerReceiver(rx, IntentFilter(WifiManager.SCAN_RESULTS_AVAILABLE_ACTION))
        runCatching { wm(app).startScan() }
        onUpdate()
        return { runCatching { app.unregisterReceiver(rx) } }
    }

    /** Joins [net] (with [password] when it is secured). Returns a short problem text, or null when the request went through. */
    fun connect(ctx: Context, net: Net, password: String): String? {
        if (!Kiosk.isOwner(ctx)) return "NEEDS KIOSK MODE"
        if (net.security == Security.ENTERPRISE) return "COMPANY (802.1X) NETWORKS ARE NOT SUPPORTED HERE"
        if (net.security == Security.WEP) return "WEP NETWORKS ARE NOT SUPPORTED"
        if (net.security != Security.OPEN && password.length < 8) return "PASSWORD: 8 CHARACTERS OR MORE"
        val w = wm(ctx)
        forget(ctx, net.ssid)
        val cfg = WifiConfiguration().apply {
            SSID = "\"${net.ssid}\""
            when (net.security) {
                Security.OPEN -> allowedKeyManagement.set(WifiConfiguration.KeyMgmt.NONE)
                Security.SAE -> { allowedKeyManagement.set(WifiConfiguration.KeyMgmt.SAE); preSharedKey = "\"$password\"" }
                else -> { allowedKeyManagement.set(WifiConfiguration.KeyMgmt.WPA_PSK); preSharedKey = "\"$password\"" }
            }
        }
        val id = runCatching { w.addNetwork(cfg) }.getOrDefault(-1)
        if (id < 0) return "THE DEVICE REFUSED THE NETWORK"
        runCatching { w.enableNetwork(id, true); w.reconnect() }
        return null
    }

    /** Joins the named network without a scan (for Accreator over the cable): an empty [password] means an open network. Returns a problem text or null. */
    fun join(ctx: Context, ssid: String, password: String): String? {
        if (!Kiosk.isOwner(ctx)) return "NEEDS KIOSK MODE (DEVICE OWNER)"
        if (password.isNotEmpty() && password.length < 8) return "PASSWORD: 8 CHARACTERS OR MORE"
        val w = wm(ctx)
        runCatching { w.isWifiEnabled = true }
        forget(ctx, ssid)
        val cfg = WifiConfiguration().apply {
            SSID = "\"$ssid\""
            if (password.isEmpty()) allowedKeyManagement.set(WifiConfiguration.KeyMgmt.NONE)
            else {
                // WPA3-only networks (seen in the last scan) use SAE; everything else the usual WPA2 password
                val caps = runCatching { w.scanResults }.getOrNull().orEmpty().filter { it.SSID == ssid }.joinToString(" ") { it.capabilities }
                if (caps.contains("SAE") && !caps.contains("PSK")) allowedKeyManagement.set(WifiConfiguration.KeyMgmt.SAE) else allowedKeyManagement.set(WifiConfiguration.KeyMgmt.WPA_PSK)
                preSharedKey = "\"$password\""
            }
        }
        val id = runCatching { w.addNetwork(cfg) }.getOrDefault(-1)
        if (id < 0) return "THE DEVICE REFUSED THE NETWORK"
        runCatching { w.enableNetwork(id, true); w.reconnect() }
        return null
    }

    /** Removes the saved network of that name (the ones Nebulos added). */
    fun forget(ctx: Context, ssid: String) {
        val w = wm(ctx)
        runCatching { w.configuredNetworks }.getOrNull().orEmpty().filter { it.SSID == "\"$ssid\"" }.forEach { runCatching { w.removeNetwork(it.networkId) } }
    }
}
