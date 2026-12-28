package com.noryan.nebulos.shared

import androidx.compose.foundation.ScrollState
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.noryan.nebulos.api.ui.coverGlow

/**
 * The iPhone's home screen: the games as a plain grid of square covers (no timeline lines; the covers are in timeline order). A touched cover shows as it does on the Nova when selected:
 * the cover glow around it, with the START / RESUME buttons over it (the shared launch sheet). [selected] is the game whose sheet is open.
 */
@Composable
fun GameGrid(games: List<ShelfGame>, art: ShelfArt, selected: Long?, onOpen: (ShelfGame) -> Unit) {
    val sorted = remember(games) { timelineOrder(games) }
    Box(Modifier.fillMaxSize().background(Color.Black)) {
        SpaceBackdrop(remember { ScrollState(0) }, 64.dp)
        LazyVerticalGrid(
            columns = GridCells.Fixed(3), modifier = Modifier.fillMaxSize(),
            contentPadding = PaddingValues(start = 20.dp, end = 20.dp, top = 72.dp, bottom = 32.dp),
            horizontalArrangement = Arrangement.spacedBy(16.dp), verticalArrangement = Arrangement.spacedBy(16.dp),
        ) {
            items(sorted, key = { it.id }) { g ->
                // (the glow is ours: a finger does not give the tile keyboard focus, which is what draws it in the timeline)
                CoverTile(g, art.cover(g), Modifier.coverGlow(selected == g.id, radius = COVER_RADIUS), onFocused = {}, onOpen = { onOpen(g) }, focusBorder = false)
            }
        }
    }
}
