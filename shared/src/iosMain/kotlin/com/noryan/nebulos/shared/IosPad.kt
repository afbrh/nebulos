@file:OptIn(kotlinx.cinterop.ExperimentalForeignApi::class)
package com.noryan.nebulos.shared

import platform.GameController.GCController

/** A game controller connected to the iPhone (MFi, Xbox, PlayStation, Switch Pro, ...): its buttons as the shared key bits, and its left stick. */
object IosPad {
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

    /** The left stick, x and y in -1..1 with y DOWN; 0, 0 when no controller or at rest (a small dead zone). */
    fun stick(): Pair<Float, Float> {
        val p = pad() ?: return 0f to 0f
        val x = p.leftThumbstick.xAxis.value; val y = -p.leftThumbstick.yAxis.value
        return if (x * x + y * y < 0.04f) 0f to 0f else x to y
    }
}
