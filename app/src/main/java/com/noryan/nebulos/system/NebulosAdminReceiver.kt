package com.noryan.nebulos.system

import android.app.admin.DeviceAdminReceiver

/** The device-owner hook for kiosk mode (see [Kiosk]). It does nothing by itself: being the device owner is what lets Nebulos lock itself in as the only screen and manage Wi-Fi and Bluetooth. */
class NebulosAdminReceiver : DeviceAdminReceiver()
