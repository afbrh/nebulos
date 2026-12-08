package com.noryan.nebulos.system

import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothManager
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter

/** Bluetooth from inside Nebulos: the paired devices, a scan for new ones, pairing and forgetting. Needs the Bluetooth permissions (granted in kiosk mode, see [Kiosk]). */
@Suppress("MissingPermission")
object BluetoothControl {
    data class Dev(val name: String, val address: String, val paired: Boolean, val connected: Boolean)

    private fun adapter(ctx: Context): BluetoothAdapter? = ctx.applicationContext.getSystemService(BluetoothManager::class.java)?.adapter

    fun available(ctx: Context) = adapter(ctx) != null
    fun enabled(ctx: Context): Boolean = runCatching { adapter(ctx)?.isEnabled == true }.getOrDefault(false)

    /** Turning Bluetooth on is a question the system asks (Android 13 no longer lets apps do it silently). */
    fun askToEnable(ctx: Context) {
        runCatching { ctx.startActivity(Intent(BluetoothAdapter.ACTION_REQUEST_ENABLE).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) }
    }

    private fun isConnected(d: BluetoothDevice): Boolean =
        runCatching { BluetoothDevice::class.java.getMethod("isConnected").invoke(d) as Boolean }.getOrDefault(false)

    private fun dev(d: BluetoothDevice) = Dev(runCatching { d.name }.getOrNull()?.takeIf { it.isNotBlank() } ?: d.address, d.address,
        d.bondState == BluetoothDevice.BOND_BONDED, isConnected(d))

    fun paired(ctx: Context): List<Dev> = runCatching { adapter(ctx)?.bondedDevices.orEmpty().map(::dev).sortedWith(compareByDescending<Dev> { it.connected }.thenBy { it.name.lowercase() }) }
        .getOrDefault(emptyList())

    /**
     * Starts a scan; [onFound] gets every device seen (named ones; paired ones are skipped) and [onDone] fires when it ends. Also answers a PIN pairing question
     * itself with 0000 (keyboards and old controllers); the other kinds of question are shown by the system. Returns what to call to stop.
     */
    fun scan(ctx: Context, onFound: (Dev) -> Unit, onDone: () -> Unit): () -> Unit {
        val app = ctx.applicationContext
        val rx = object : BroadcastReceiver() {
            override fun onReceive(c: Context?, i: Intent?) {
                when (i?.action) {
                    BluetoothDevice.ACTION_FOUND -> i.getParcelableExtra<BluetoothDevice>(BluetoothDevice.EXTRA_DEVICE)?.let { d ->
                        if (d.bondState != BluetoothDevice.BOND_BONDED && !runCatching { d.name }.getOrNull().isNullOrBlank()) onFound(dev(d))
                    }
                    BluetoothAdapter.ACTION_DISCOVERY_FINISHED -> onDone()
                    BluetoothDevice.ACTION_PAIRING_REQUEST -> {
                        val d = i.getParcelableExtra<BluetoothDevice>(BluetoothDevice.EXTRA_DEVICE)
                        if (d != null && i.getIntExtra(BluetoothDevice.EXTRA_PAIRING_VARIANT, -1) == BluetoothDevice.PAIRING_VARIANT_PIN) {
                            runCatching { d.setPin("0000".toByteArray()); abortBroadcast() }
                        }
                    }
                }
            }
        }
        val f = IntentFilter().apply {
            addAction(BluetoothDevice.ACTION_FOUND); addAction(BluetoothAdapter.ACTION_DISCOVERY_FINISHED); addAction(BluetoothDevice.ACTION_PAIRING_REQUEST)
            priority = IntentFilter.SYSTEM_HIGH_PRIORITY
        }
        app.registerReceiver(rx, f)
        runCatching { adapter(app)?.let { it.cancelDiscovery(); it.startDiscovery() } }
        return { runCatching { adapter(app)?.cancelDiscovery() }; runCatching { app.unregisterReceiver(rx) } }
    }

    fun pair(ctx: Context, address: String): Boolean = runCatching { adapter(ctx)?.getRemoteDevice(address)?.createBond() == true }.getOrDefault(false)

    fun forget(ctx: Context, address: String): Boolean = runCatching {
        val d = adapter(ctx)?.getRemoteDevice(address) ?: return false
        BluetoothDevice::class.java.getMethod("removeBond").invoke(d) as Boolean
    }.getOrDefault(false)
}
