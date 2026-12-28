@file:OptIn(kotlinx.cinterop.ExperimentalForeignApi::class)
package com.noryan.nebulos.shared

import androidx.compose.runtime.*
import kotlinx.coroutines.delay
import platform.GameController.GCController

/** A game controller connected to the iPhone (MFi, Xbox, PlayStation, Switch Pro, ...): its buttons as the shared key bits, and its left stick. */
object IosPad {
    /** A real controller is connected (in the simulator: NB_FAKE_PAD=1 stands in for one, NB_FAKE_PAD=0 ignores any it reports). */
    fun connected(): Boolean = (platform.Foundation.NSProcessInfo.processInfo.environment["NB_FAKE_PAD"] as? String)?.let { it != "0" } ?: (pad() != null)

    private fun pad() = GCController.controllers().firstNotNullOfOrNull { (it as? GCController)?.extendedGamepad }

    /** The buttons held, in [GbKey] bits (the labels 1:1: A is A, B is B, X is X, Y is Y). */
    fun keys(): Int {
        val p = pad() ?: return 0
        var k = 0
        if (p.buttonA.isPressed()) k = k or GbKey.A
        if (p.buttonB.isPressed()) k = k or GbKey.B
        if (p.buttonX.isPressed()) k = k or GbKey.X
        if (p.buttonY.isPressed()) k = k or GbKey.Y
        if (p.leftShoulder.isPressed()) k = k or GbKey.L
        if (p.rightShoulder.isPressed()) k = k or GbKey.R
        if (p.buttonOptions?.isPressed() == true) k = k or GbKey.SELECT
        if (p.buttonMenu.isPressed()) k = k or GbKey.START
        if (p.dpad.up.isPressed()) k = k or GbKey.UP
        if (p.dpad.down.isPressed()) k = k or GbKey.DOWN
        if (p.dpad.left.isPressed()) k = k or GbKey.LEFT
        if (p.dpad.right.isPressed()) k = k or GbKey.RIGHT
        return k
    }

    // simulator testing aid: NB_MENU=RIGHT,A,... presses these one after another, 1.5 s apart, starting 4 s after launch
    private val script = (platform.Foundation.NSProcessInfo.processInfo.environment["NB_MENU"] as? String)?.split(',')
    private val started = kotlin.time.TimeSource.Monotonic.markNow()
    private fun scripted(): Int? {
        val steps = script ?: return null
        val t = started.elapsedNow().inWholeMilliseconds - 4000
        if (t < 0 || t / 1500 >= steps.size || t % 1500 > 120) return 0
        return mapOf("UP" to GbKey.UP, "DOWN" to GbKey.DOWN, "LEFT" to GbKey.LEFT, "RIGHT" to GbKey.RIGHT, "A" to GbKey.A, "B" to GbKey.B,
            "SELECT" to GbKey.SELECT, "START" to GbKey.START)[steps[(t / 1500).toInt()]] ?: 0
    }

    /** [keys] for the menus: the left stick moves like the D-pad. */
    fun menuKeys(): Int {
        scripted()?.let { return it }
        val (x, y) = stick()
        var k = keys()
        if (x < -0.5f) k = k or GbKey.LEFT
        if (x > 0.5f) k = k or GbKey.RIGHT
        if (y < -0.5f) k = k or GbKey.UP
        if (y > 0.5f) k = k or GbKey.DOWN
        return k
    }

    /** The left stick, x and y in -1..1 with y DOWN; 0, 0 when no controller or at rest (a small dead zone). */
    fun stick(): Pair<Float, Float> {
        val p = pad() ?: return 0f to 0f
        val x = p.leftThumbstick.xAxis.value; val y = -p.leftThumbstick.yAxis.value
        return if (x * x + y * y < 0.04f) 0f to 0f else x to y
    }
}

/** [IosPad.connected] as Compose state, so the on-screen controls hide and come back while a game runs. */
@Composable
fun controllerConnected(): Boolean {
    var on by remember { mutableStateOf(IosPad.connected()) }
    LaunchedEffect(Unit) { while (true) { on = IosPad.connected(); delay(500) } }
    return on
}
