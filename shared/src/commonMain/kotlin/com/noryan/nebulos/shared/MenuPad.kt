package com.noryan.nebulos.shared

import androidx.compose.runtime.*

/** A controller button, for the menus. */
enum class MenuButton { UP, DOWN, LEFT, RIGHT, A, B, X, SELECT, START }

/**
 * Menu control for platforms where a controller does not arrive as key events (the iPhone): the screen on top gets each press first.
 * On Android the D-pad comes through Compose's own key events, so nothing is ever sent here.
 */
object MenuPad {
    private val handlers = ArrayList<(MenuButton) -> Boolean>()
    /** True once a controller has pressed something: the START / RESUME buttons then show which one is chosen. */
    var used by mutableStateOf(false)
        private set

    fun send(b: MenuButton) { used = true; for (i in handlers.indices.reversed()) if (handlers[i](b)) return }

    @Composable
    fun Handler(handler: (MenuButton) -> Boolean) {
        val now = rememberUpdatedState(handler)
        DisposableEffect(Unit) {
            val h: (MenuButton) -> Boolean = { now.value(it) }
            handlers.add(h)
            onDispose { handlers.remove(h) }
        }
    }

    /** Turns held [GbKey] bits into presses; a held direction repeats. */
    suspend fun poll(keys: () -> Int) {
        val map = listOf(GbKey.UP to MenuButton.UP, GbKey.DOWN to MenuButton.DOWN, GbKey.LEFT to MenuButton.LEFT, GbKey.RIGHT to MenuButton.RIGHT,
            GbKey.A to MenuButton.A, GbKey.B to MenuButton.B, GbKey.X to MenuButton.X, GbKey.SELECT to MenuButton.SELECT, GbKey.START to MenuButton.START)
        val wait = IntArray(map.size)
        var last = keys()      // a button still held from the game that just closed is not a press
        while (true) {
            kotlinx.coroutines.delay(16)
            val now = keys()
            map.forEachIndexed { i, (bit, button) ->
                if (now and bit == 0) return@forEachIndexed
                if (last and bit == 0) { wait[i] = 24; send(button) }
                else if (i < 4 && --wait[i] <= 0) { wait[i] = 9; send(button) }
            }
            last = now
        }
    }
}
