package com.noryan.nebulos.core.mm3d

import android.app.Activity
import android.content.Context
import android.content.Intent
import com.noryan.nebulos.api.CoreDescriptor
import com.noryan.nebulos.api.CoreRegistry
import com.noryan.nebulos.api.LaunchRequest
import com.noryan.nebulos.api.System

/**
 * Nintendo 3DS via the Majora ReMasked fork of Azahar (GPL-2.0-or-later). It REPLACES the Azahar core: same Java package and
 * native library. v0 hosts the fork's own launcher (game setup from the user's ROM, settings, emulation) in the `:mm3d` process;
 * the shared Nebulos menu / input mapper are not wired in yet (see docs/mm3d-core-plan.md).
 */
object Mm3dCore : CoreDescriptor {
    override val id = "mm3d"
    override val displayName = "Majora ReMasked (Nintendo 3DS)"
    override val systems = setOf(System.N3DS)
    override val extensions = setOf("3ds", "cci", "cxi", "cia", "app")
    override val version = "Majora ReMasked (Azahar fork, nebulos-core)"

    private const val LAUNCH_ACTIVITY = "org.citra.citra_emu.activities.DekuiLaunchActivity"

    override fun launchIntent(ctx: Context, request: LaunchRequest): Intent =
        Intent().setClassName(ctx.packageName, LAUNCH_ACTIVITY).apply {
            putExtra("nebulos.title", "Majora ReMasked")
            if (ctx !is Activity) addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }

    fun register() { CoreRegistry.register(this) }
}
