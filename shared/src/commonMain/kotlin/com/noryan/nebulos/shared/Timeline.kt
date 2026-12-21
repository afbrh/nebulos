package com.noryan.nebulos.shared

// The place of every game on the series timelines, moved out of the Android app so the iOS app draws the same map. A game is matched by its title.

/** From one cover's left edge to the next one's, in cover widths: the gap between them is half a cover. */
const val COL_STEP = 1.5f

/**
 * One place on the Zelda timeline: [keys] are fragments of the game titles that sit here (a leading "=" = the whole title; empty = a blank placeholder for a game that is not in the
 * library yet; two or more = a stack of games the user flips through with up / down); [col]/[row] its cell (columns are [COL_STEP] tiles apart, the line runs through the gap between them).
 */
class TimelineNode(val keys: List<String>, val col: Float, val row: Int)
/** A [TimelineNode] with the number of the timeline it is on (0 = the top one). */
class TimelinePlace(val node: TimelineNode, val sec: Int)

val ZELDA_NODES = listOf(
    TimelineNode(listOf("skyward sword"), 0f, 1), TimelineNode(listOf("minish cap"), 1f, 1), TimelineNode(listOf("-n64:ocarina of time", "n64:ocarina of time", "-n64:=the legend of zelda - ocarina of time 3d"), 2f, 1) /* a stack: the Switch 2 game in front, the N64 original (Ship of Harkinian) behind it, the 3DS remake (Azahar) at the back */,
    // After Ocarina of Time the three branches run side by side, one game per column, in release order across all of them: Majora's Mask, Twilight Princess, Wind Waker, Phantom Hourglass,
    // Spirit Tracks, then A Link to the Past and what follows it. Each game stays on its own branch's line (top, middle or bottom). (Four Swords, Four Swords Adventures and Tri Force Heroes were removed 2026-12-21.)
    TimelineNode(listOf("wind waker"), 5f, 0), TimelineNode(listOf("a link to the past"), 8f, 1), TimelineNode(listOf("-n64:majora", "n64:majora"), 3f, 2) /* a stack: the 3D game in front, the N64 original (2 Ship 2 Harkinian) behind */,
    TimelineNode(listOf("phantom hourglass"), 6f, 0), TimelineNode(listOf("spirit tracks"), 7f, 0),
    TimelineNode(listOf("twilight princess"), 4f, 2),
    // on from A Link to the Past
    TimelineNode(listOf("-f:dx.gbc:awakening", "f:dx.gbc:awakening"), 9f, 1) /* a stack: the Switch remake in front, the Game Boy Color original behind */, TimelineNode(listOf("oracle of ages", "oracle of seasons"), 10f, 1) /* a stack */, TimelineNode(listOf("a link between worlds"), 11f, 1),
    TimelineNode(listOf("echoes of wisdom"), 12f, 1), TimelineNode(listOf("=the legend of zelda"), 13f, 1), TimelineNode(listOf("adventure of link"), 14f, 1),
    // a separate line, two tiles of space after Zelda II
    TimelineNode(listOf("breath of the wild"), 15.43f, 1), TimelineNode(listOf("tears of the kingdom"), 16.43f, 1),
)
/** One collection's Timeline: its places, the lines between them (indexes into [nodes], earlier game to later) and which games belong to it. */
class TimelineSpec(val nodes: List<TimelineNode>, val edges: List<Pair<Int, Int>>, val owns: (String) -> Boolean)

val ZELDA_TIMELINE_OWNS: (String) -> Boolean = { it.startsWith("the legend of zelda", ignoreCase = true) }
/** Lines between nodes (indexes into [TIMELINE_NODES], from the earlier game to the later one). */
val ZELDA_EDGES = listOf(0 to 1, 1 to 2, 2 to 3, 2 to 4, 2 to 5, 3 to 6, 6 to 7, 5 to 8,
    4 to 9, 9 to 10, 10 to 11, 11 to 12, 12 to 13, 13 to 14, 15 to 16)

val ZELDA_TIMELINE = TimelineSpec(ZELDA_NODES, ZELDA_EDGES, ZELDA_TIMELINE_OWNS)

/** Metroid, in the order the user chose: Metroid / Zero Mission (a stack), Prime, Prime 2, Prime 3, Metroid II / Samus Returns (a stack), Super Metroid, Other M, Prime 4, Fusion, Dread. One line. */
val METROID_TIMELINE = TimelineSpec(
    listOf(
        TimelineNode(listOf("=metroid", "zero mission"), 0f, 1), TimelineNode(listOf("=metroid prime"), 1f, 1), TimelineNode(listOf("prime 2"), 2f, 1), TimelineNode(listOf("prime 3"), 3f, 1),
        TimelineNode(listOf("return of samus", "samus returns"), 4f, 1), TimelineNode(listOf("super metroid"), 5f, 1), TimelineNode(listOf("other m"), 6f, 1),
        TimelineNode(listOf("prime 4"), 7f, 1), TimelineNode(listOf("fusion"), 8f, 1), TimelineNode(listOf("dread"), 9f, 1),
    ),
    (0..8).map { it to it + 1 },
    { it.contains("metroid", ignoreCase = true) })

/** Jak and Daxter: the trilogy in release order, one line. */
val JAK_TIMELINE = TimelineSpec(
    listOf(TimelineNode(listOf("jak and daxter"), 0f, 1), TimelineNode(listOf("jak ii"), 1f, 1), TimelineNode(listOf("jak 3"), 2f, 1)),
    listOf(0 to 1, 1 to 2),
    { it.startsWith("jak", ignoreCase = true) })

/** The series that have a Timeline, top to bottom. */
val TIMELINE_SPECS = listOf(ZELDA_TIMELINE, METROID_TIMELINE, JAK_TIMELINE)

