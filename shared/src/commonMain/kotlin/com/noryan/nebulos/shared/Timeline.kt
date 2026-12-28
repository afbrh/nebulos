package com.noryan.nebulos.shared

// The place of every game on the series timelines, moved out of the Android app so the iOS app draws the same map. A game is matched by its title.

/** From one cover's left edge to the next one's, in cover widths: the gap between them is half a cover. */
const val COL_STEP = 1.5f

/**
 * One place on the Zelda timeline: [keys] are fragments of the game titles that sit here (a leading "=" = the whole title; empty = a blank placeholder for a game that is not in the
 * library yet; two or more = a stack of games the user flips through with up / down); [col]/[row] its cell (columns are [COL_STEP] tiles apart, the line runs through the gap between them).
 */
class TimelineNode(val keys: List<String>, val col: Float, val row: Int,
    /** No blank place when the game is missing: the line closes up. */
    val optional: Boolean = false)
/**
 * Whether a place's key names this game. "n64:" before a key = only an N64 game (the Ship of Harkinian ports); "-n64:" = any game but an N64 one (the remake in front of the N64 original).
 * "f:<text>:" = only games whose file name contains <text> (the Game Boy original of a remade game, .gb or .gbc: "f:.gb:awakening"); "-f:<text>:" = all the others. A leading "=" = the whole title.
 */
fun keyFits(key: String, g: ShelfGame): Boolean {
    var k = key
    if (k.startsWith("f:") || k.startsWith("-f:")) {
        val not = k.startsWith("-")
        val rest = k.substringAfter(':')
        if (g.fileName.lowercase().contains(rest.substringBefore(':').lowercase()) == not) return false
        k = rest.substringAfter(':')
    }
    if (k.startsWith("n64:")) { if (g.system != "N64") return false; k = k.removePrefix("n64:") }
    if (k.startsWith("-n64:")) { if (g.system == "N64") return false; k = k.removePrefix("-n64:") }
    val title = g.title.lowercase()
    return if (k.startsWith("=")) title == k.substring(1) else title.contains(k)
}

/** The games in story order: series by series as on the Timeline, left to right, a stack front to back. Games with no place come last, by title. */
fun timelineOrder(games: List<ShelfGame>): List<ShelfGame> {
    fun rank(g: ShelfGame): Float {
        TIMELINE_SPECS.forEachIndexed { s, spec ->
            if (spec.owns(g.title)) spec.nodes.forEach { n ->
                val i = n.keys.indexOfFirst { keyFits(it, g) }
                if (i >= 0) return s * 1000f + n.col + i * 0.01f
            }
        }
        return Float.MAX_VALUE
    }
    return games.sortedWith(compareBy<ShelfGame> { rank(it) }.thenBy { it.title.lowercase() })
}

/** A [TimelineNode] with the number of the timeline it is on (0 = the top one). */
class TimelinePlace(val node: TimelineNode, val sec: Int)

val ZELDA_NODES = listOf(
    TimelineNode(listOf("skyward sword"), 0f, 1), TimelineNode(listOf("minish cap"), 1f, 1), TimelineNode(listOf("-n64:ocarina of time", "n64:ocarina of time", "-n64:=the legend of zelda - ocarina of time 3d"), 3f, 1) /* a stack: the Switch 2 game in front, the N64 original (Ship of Harkinian) behind it, the 3DS remake (Azahar) at the back */,
    // After Ocarina of Time the three branches follow one another on the one line, so left / right walks every game in order: Majora's Mask and Twilight Princess, then Wind Waker and the DS games,
    // then A Link to the Past and what follows it. The lines between them (ZELDA_EDGES, ZELDA_ARCS) say which game follows which.
    TimelineNode(listOf("wind waker"), 7f, 1), TimelineNode(listOf("a link to the past"), 10f, 1), TimelineNode(listOf("-n64:majora", "n64:majora"), 4f, 1) /* a stack: the 3D game in front, the N64 original (2 Ship 2 Harkinian) behind */,
    TimelineNode(listOf("phantom hourglass"), 8f, 1), TimelineNode(listOf("spirit tracks"), 9f, 1),
    TimelineNode(listOf("twilight princess"), 5f, 1),
    // on from A Link to the Past
    TimelineNode(listOf("-f:.gb:awakening", "f:.gb:awakening"), 11f, 1) /* a stack: the Switch remake in front, the Game Boy Color original behind */, TimelineNode(listOf("oracle of seasons"), 12f, 1), TimelineNode(listOf("oracle of ages"), 13f, 1), TimelineNode(listOf("a link between worlds"), 14f, 1),
    TimelineNode(listOf("echoes of wisdom"), 16f, 1), TimelineNode(listOf("=the legend of zelda"), 17f, 1), TimelineNode(listOf("adventure of link"), 18f, 1),
    // a separate line, two tiles of space after Zelda II
    TimelineNode(listOf("breath of the wild"), 19.43f, 1), TimelineNode(listOf("tears of the kingdom"), 20.43f, 1),
    // (at the end of the list so the indexes above stay; [col] puts each in its place on the line)
    TimelineNode(listOf("=the legend of zelda - four swords"), 2f, 1, optional = true) /* 18 */, TimelineNode(listOf("four swords adventures"), 6f, 1, optional = true) /* 19 */,
    TimelineNode(listOf("triforce heroes", "tri force heroes"), 15f, 1, optional = true) /* 20 */,
)
/** One collection's Timeline: its places, the lines between them (indexes into [nodes], earlier game to later) and which games belong to it. */
class TimelineSpec(val nodes: List<TimelineNode>, val edges: List<Pair<Int, Int>>, val owns: (String) -> Boolean,
    /** Edges that pass other games: the line leaves the cover's top (-1) or bottom (+1), runs past them and comes back in on the same side. */
    val arcs: Map<Pair<Int, Int>, Int> = emptyMap(),
    /** Only the places whose game is in the library are shown, closed up into one line. (Otherwise a missing game keeps its blank place.) */
    val installedOnly: Boolean = false)

/** The places to draw for these games: an empty [TimelineNode.optional] place (every empty place with [TimelineSpec.installedOnly]) is dropped and the line closes up. */
fun TimelineSpec.installed(games: List<ShelfGame>): TimelineSpec {
    val mine = games.filter { owns(it.title) }
    val gone = nodes.indices.filter { i -> (installedOnly || nodes[i].optional) && nodes[i].keys.none { k -> mine.any { keyFits(k, it) } } }
    if (gone.isEmpty() || gone.size == nodes.size) return this
    var lines = edges
    for (x in gone) {      // what led into the place now leads to what followed it
        val into = lines.filter { it.second == x }.map { it.first }
        val out = lines.filter { it.first == x }.map { it.second }
        lines = lines.filter { it.first != x && it.second != x } + into.flatMap { a -> out.map { a to it } }
    }
    val kept = nodes.indices.filter { it !in gone }
    val index = kept.withIndex().associate { (new, old) -> old to new }
    val shownNodes = kept.map { i -> val n = nodes[i]; TimelineNode(n.keys, n.col - gone.count { nodes[it].col < n.col }, n.row, n.optional) }
    return TimelineSpec(shownNodes, lines.map { (a, b) -> index.getValue(a) to index.getValue(b) }, owns,
        arcs.entries.mapNotNull { (e, side) -> val a = index[e.first]; val b = index[e.second]; if (a == null || b == null) null else (a to b) to side }.toMap(), installedOnly)
}

val ZELDA_TIMELINE_OWNS: (String) -> Boolean = { it.startsWith("the legend of zelda", ignoreCase = true) }
/** Lines between nodes (indexes into [TIMELINE_NODES], from the earlier game to the later one). */
val ZELDA_EDGES = listOf(0 to 1, 1 to 18, 18 to 2, 2 to 3, 2 to 4, 2 to 5, 3 to 6, 6 to 7, 5 to 8,
    8 to 19, 4 to 9, 9 to 10, 10 to 11, 11 to 12, 12 to 20, 20 to 13, 13 to 14, 14 to 15, 16 to 17)

/** Ocarina of Time to Wind Waker goes over the top, Ocarina of Time to A Link to the Past underneath. */
val ZELDA_ARCS = mapOf((2 to 3) to -1, (2 to 4) to 1)

val ZELDA_TIMELINE = TimelineSpec(ZELDA_NODES, ZELDA_EDGES, ZELDA_TIMELINE_OWNS, ZELDA_ARCS)

/** Metroid, in the order the user chose: Metroid / Zero Mission (a stack), Prime, Prime 2, Prime 3, Metroid II / Samus Returns (a stack), Super Metroid, Other M, Prime 4, Fusion, Dread. One line. */
val METROID_TIMELINE = TimelineSpec(
    listOf(
        TimelineNode(listOf("=metroid", "zero mission"), 0f, 1), TimelineNode(listOf("=metroid prime"), 1f, 1), TimelineNode(listOf("prime 2"), 2f, 1), TimelineNode(listOf("prime 3"), 3f, 1),
        TimelineNode(listOf("return of samus", "samus returns"), 4f, 1), TimelineNode(listOf("super metroid"), 5f, 1), TimelineNode(listOf("other m"), 6f, 1),
        TimelineNode(listOf("prime 4"), 7f, 1), TimelineNode(listOf("fusion"), 8f, 1), TimelineNode(listOf("dread"), 9f, 1),
    ),
    (0..8).map { it to it + 1 },
    { it.contains("metroid", ignoreCase = true) },
    installedOnly = true)

/** Jak and Daxter: the trilogy in release order, one line. */
val JAK_TIMELINE = TimelineSpec(
    listOf(TimelineNode(listOf("jak and daxter"), 0f, 1), TimelineNode(listOf("jak ii"), 1f, 1), TimelineNode(listOf("jak 3"), 2f, 1)),
    listOf(0 to 1, 1 to 2),
    { it.startsWith("jak", ignoreCase = true) })

/** The series that have a Timeline, top to bottom. */
val TIMELINE_SPECS = listOf(ZELDA_TIMELINE, METROID_TIMELINE, JAK_TIMELINE)

