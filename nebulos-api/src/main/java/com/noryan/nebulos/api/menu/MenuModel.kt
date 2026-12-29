package com.noryan.nebulos.api.menu

import android.view.KeyEvent
import android.view.MotionEvent
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import com.noryan.nebulos.api.CoreSession
import com.noryan.nebulos.api.MenuAction
import com.noryan.nebulos.api.Pad
import java.util.concurrent.Executors

/** One visible row in the flattened menu list. */
sealed interface MenuRowModel {
    data class Top(val action: MenuAction) : MenuRowModel
    /** "Undo Save State": puts back the state the last save replaced. Shown only while there is one. */
    object Undo : MenuRowModel
    data class Slot(val slot: Int) : MenuRowModel
    data class Bind(val pad: Pad) : MenuRowModel
    data class Hot(val action: MenuAction) : MenuRowModel
    data class Confirm(val yes: Boolean) : MenuRowModel
    /** The session's optional setting row ([com.noryan.nebulos.api.OptionCycleSupport]). */
    object Option : MenuRowModel
    /** The session's optional on/off row ([com.noryan.nebulos.api.ToggleOptionSupport]). */
    object Toggle : MenuRowModel
    /** The session's second on/off row ([com.noryan.nebulos.api.SecondToggleOptionSupport]). */
    object Toggle2 : MenuRowModel
    object Reset : MenuRowModel
    object ClearHotkey : MenuRowModel
    /** The screen brightness, when the host gives the menu [SystemLevels]: the same three levels as Settings. */
    object Brightness : MenuRowModel
    /** The performance mode, Normal / Standard / High, when the host can set it ([com.noryan.nebulos.api.GpuSpeed]). */
    object Performance : MenuRowModel
}

/** The screen brightness as a percentage (0..100), for the menu's Brightness row. The host (the activity) implements it. Volume is the device's own keys. */
interface SystemLevels {
    fun brightness(): Int
    fun setBrightness(percent: Int)
}

/** Logical navigation input, independent of the physical source. */
enum class MenuNav { UP, DOWN, LEFT, RIGHT, SELECT, BACK }

/**
 * All menu behaviour. UI observes it; hosts feed it [nav]/[onKeyEvent]/[onMotionEvent]. Same instance logic for every core.
 * The session is paused when [open] is called and resumed in [close].
 */
class MenuModel(
    val session: CoreSession,
    val system: com.noryan.nebulos.api.System = com.noryan.nebulos.api.System.OTHER,
    val mapping: MappingBackend,
    val hotkeys: HotkeyBackend,
    var gate: MenuInputGate = NoopMenuInputGate,
    /** Called when the menu should be dismissed (host hides the view). */
    var onDismiss: () -> Unit = {},
    /** Fast Forward row: [onFastForward] flips fast forward (host), [isFastForwarding] says whether it is on (the row is highlighted). */
    var onFastForward: () -> Unit = {},
    var isFastForwarding: () -> Boolean = { false },
    /** A short banner for results shown after the menu has gone (host: NebulosUi notice). */
    var notice: (String) -> Unit = {},
    val slots: Int = CoreSessionBase.SLOTS,
) {
    /** Called (main thread) after the quick slot was written from the menu, so the host can tell the home screen a state exists. */
    var onQuickSaved: (() -> Unit)? = null
    var isOpen by mutableStateOf(false); private set
    var expanded by mutableStateOf<MenuAction?>(null); private set
    var cursor by mutableStateOf(0); private set
    /** Which of the side-by-side pair (0 = Load, 1 = Save) the cursor last sat on, so UP/DOWN return to it. */
    private var lastPair = 0
    var status by mutableStateOf(""); private set
    var capturingPad by mutableStateOf<Pad?>(null); private set
    var capturingHotkey by mutableStateOf<MenuAction?>(null); private set
    /** Bumped whenever slot/binding data may have changed so rows re-read it. */
    var revision by mutableStateOf(0); private set
    /** True while the last save left a previous state that "Undo Save State" can put back (read off the main thread, see [refreshUndo]). */
    private var undoOk by mutableStateOf(false)
    private fun refreshUndo() {
        val u = session as? StateUndoSupport ?: return
        worker.execute { val ok = runCatching { u.canUndoSave(com.noryan.nebulos.api.NebulosCoreHost.QUICK_SLOT) }.getOrDefault(false); main.post { undoOk = ok } }
    }
    /** True while a capture runs that must see RAW events (backend without live capture); router-routed otherwise. */
    val capturingRaw get() = (capturingPad != null && !mapping.liveCapture) || (capturingHotkey != null && !hotkeys.liveCapture)
    val capturing get() = capturingPad != null || capturingHotkey != null

    private var comboPeak = emptySet<Int>()
    private val heldCombo = linkedSetOf<Int>()
    private val worker = Executors.newSingleThreadExecutor { Thread(it, "nebulos-state").apply { isDaemon = true } }
    private var wasPausedByUs = false
    /** Set by the host: shows the Brightness row at the top of the menu. */
    var levels: SystemLevels? = null
    /** Set by the host: shows the Performance row under Brightness. */
    var speed: com.noryan.nebulos.api.GpuSpeed.Control? = null
    private var lastAxisNav = 0L
    private val main = android.os.Handler(android.os.Looper.getMainLooper())

    val rows: List<MenuRowModel> get() = buildList {
        for (a in TOP) {
            // A game without save states shows nothing about them.
            if (!hasStates && (a == MenuAction.LOAD_STATE || a == MenuAction.SAVE_STATE)) continue
            if (a == MenuAction.FAST_FORWARD && undoOk && hasStates) add(MenuRowModel.Undo)
            if (a == MenuAction.FAST_FORWARD && session !is com.noryan.nebulos.api.FastForwardSupport) continue
            if (a == MenuAction.CLOSE_GAME && levels != null) add(MenuRowModel.Brightness)
            if (a == MenuAction.CLOSE_GAME && speed != null) add(MenuRowModel.Performance)
            if (a == MenuAction.CLOSE_GAME && option != null) add(MenuRowModel.Option)
            if (a == MenuAction.CLOSE_GAME && toggle != null) add(MenuRowModel.Toggle)
            if (a == MenuAction.CLOSE_GAME && toggle2 != null) add(MenuRowModel.Toggle2)
            add(MenuRowModel.Top(a))
            if (a == expanded) when (a) {
                MenuAction.CLOSE_GAME -> { add(MenuRowModel.Confirm(true)); add(MenuRowModel.Confirm(false)) }
                MenuAction.CHANGE_CONTROLLER_MAPPING -> { mapping.pads.forEach { add(MenuRowModel.Bind(it)) }; add(MenuRowModel.Reset) }
                MenuAction.SET_HOTKEYS -> { hotkeys.actions.forEach { add(MenuRowModel.Hot(it)) }; add(MenuRowModel.Reset) }
                MenuAction.SAVE_STATE, MenuAction.LOAD_STATE, MenuAction.FAST_FORWARD -> {}   // single state: acts directly, no slot list
            }
        }
    }

    /**
     * Row indices in the order they are drawn, top to bottom: Brightness is on top and Close Game at the bottom. Between them, whole
     * groups (a row plus the rows it expanded into) are drawn in reverse, so Save/Load State (when the game has states; one slot,
     * index 0 stands for the pair) sit just above Close Game. Rows inside a group keep their natural order. UP/DOWN walk this order.
     */
    val displayOrder: List<Int> get() {
        val list = rows
        val groups = mutableListOf<MutableList<Int>>()
        list.forEachIndexed { i, r ->
            val starts = r == MenuRowModel.Brightness || r == MenuRowModel.Performance || r == MenuRowModel.Option || r == MenuRowModel.Toggle || r == MenuRowModel.Toggle2 || r == MenuRowModel.Undo || r is MenuRowModel.Top
            if (hasStates && i == 1) return@forEachIndexed   // Load State is drawn on Save State's line
            if (starts || groups.isEmpty()) groups += mutableListOf(i) else groups.last() += i
        }
        fun place(g: List<Int>): Int {
            val r = list[g.first()]
            return when {
                r == MenuRowModel.Brightness -> 0
                r == MenuRowModel.Performance -> 1
                r is MenuRowModel.Top && r.action == MenuAction.CLOSE_GAME -> 3
                else -> 2
            }
        }
        return groups.asReversed().sortedBy(::place).flatten()
    }

    /** Which of [BRIGHTNESS_STEPS] is nearest the screen's brightness; null without [levels]. */
    val brightnessStep: Int? get() {
        @Suppress("UNUSED_EXPRESSION") revision
        val now = levels?.brightness() ?: return null
        return BRIGHTNESS_STEPS.indices.minBy { kotlin.math.abs(BRIGHTNESS_STEPS[it] - now) }
    }
    fun setBrightnessStep(i: Int) {
        val l = levels ?: return
        runCatching { l.setBrightness(BRIGHTNESS_STEPS[i.coerceIn(0, BRIGHTNESS_STEPS.lastIndex)]) }
        revision++
    }

    /** The Performance row's mode; null without [speed]. */
    val performanceMode: com.noryan.nebulos.api.GpuSpeed.Mode? get() { @Suppress("UNUSED_EXPRESSION") revision; return speed?.mode }
    fun setPerformanceMode(mode: com.noryan.nebulos.api.GpuSpeed.Mode) { speed?.choose(mode); revision++ }

    /** [by] steps along the modes; [wrap] goes round from High to Normal (selecting), else it stops at the ends. */
    private fun stepPerformance(by: Int, wrap: Boolean) {
        val all = com.noryan.nebulos.api.GpuSpeed.Mode.entries
        val at = performanceMode?.ordinal ?: return
        setPerformanceMode(all[if (wrap) (at + by + all.size) % all.size else (at + by).coerceIn(0, all.lastIndex)])
    }

    private val option get() = (session as? com.noryan.nebulos.api.OptionCycleSupport)?.takeIf { it.optionAvailable }
    /** Row text for the optional setting, e.g. "Resolution: 2x"; null when the session has none. */
    val optionText: String? get() { @Suppress("UNUSED_EXPRESSION") revision; return option?.let { "${it.optionLabel}: ${it.optionValue()}" } }
    private val toggle get() = (session as? com.noryan.nebulos.api.ToggleOptionSupport)?.takeIf { it.toggleAvailable }
    /** Row text for the optional on/off setting, e.g. "Integer Scale: On"; null when the session has none. */
    val toggleText: String? get() { @Suppress("UNUSED_EXPRESSION") revision; return toggle?.let { "${it.toggleLabel}: ${if (it.toggleValue()) "On" else "Off"}" } }
    /** The optional row's label and value when the session asks for the OFF / ON switch; null: the text row. */
    val toggleSwitch: Pair<String, Boolean>? get() { @Suppress("UNUSED_EXPRESSION") revision; return toggle?.takeIf { it.toggleIsSwitch }?.let { it.toggleLabel to it.toggleValue() } }
    fun setToggle(on: Boolean) { if (toggle?.toggleValue() != on) activate(MenuRowModel.Toggle) }
    private val toggle2 get() = (session as? com.noryan.nebulos.api.SecondToggleOptionSupport)?.takeIf { it.secondToggleAvailable }
    val toggle2Text: String? get() { @Suppress("UNUSED_EXPRESSION") revision; return toggle2?.let { "${it.secondToggleLabel}: ${if (it.secondToggleValue()) "On" else "Off"}" } }
    private fun rowIndex(a: MenuAction) = rows.indexOfFirst { it is MenuRowModel.Top && it.action == a }.coerceAtLeast(0)

    fun open() {
        if (isOpen) return
        isOpen = true; expanded = null; lastPair = 1
        cursor = if (hasStates) 1 else 0   // starts on Save State (row 1), else on the first row, never on Close Game
        status = ""; capturingPad = null; capturingHotkey = null
        gate.setMenuOpen(true)
        refreshUndo()
        session.pause(); wasPausedByUs = true
    }

    /** [resume] false keeps the game paused (a save in flight), [resumeAfterSave] lets it go once the state is written. */
    fun close(resume: Boolean = true) {
        if (!isOpen) return
        isOpen = false; expanded = null; capturingPad = null; capturingHotkey = null
        main.removeCallbacks(timeout); repeatPad = null; main.removeCallbacks(repeater)
        mapping.cancelCapture(); hotkeys.cancelCapture()
        gate.setMenuOpen(false)
        if (resume && wasPausedByUs) { wasPausedByUs = false; session.resume() }
        onDismiss()
    }

    /** Face-button label, with the PlayStation symbol for PS-family systems (A=Circle...). */
    fun padLabel(p: Pad): String {
        val ps = if (system.family == com.noryan.nebulos.api.System.Family.PLAYSTATION) com.noryan.nebulos.api.PsFace.of(p) else null
        return if (ps != null) "${p.name} (${ps.name.lowercase().replaceFirstChar { it.uppercase() }})" else p.name
    }

    /** Non-null when this core cannot save/load states (session implements [StateSupport]); shown inline, rows greyed. */
    val stateUnavailableReason: String? get() = (session as? StateSupport)?.stateUnavailableReason
    val hasStates: Boolean get() = stateUnavailableReason == null
    /** How many rows are drawn side by side on the first line: Load and Save State, or none. */
    val pairCount: Int get() = if (hasStates) PAIR else 0
    fun isDisabled(a: MenuAction) = (a == MenuAction.SAVE_STATE || a == MenuAction.LOAD_STATE) && stateUnavailableReason != null

    fun toggle() = if (isOpen) close() else open()

    private fun collapse() {
        val e = expanded ?: return
        expanded = null; cursor = rowIndex(e); status = ""
    }

    fun nav(n: MenuNav) {
        if (!isOpen) return
        if (capturing) { if (n == MenuNav.BACK) cancelCapture(); return }
        val list = rows
        when (n) {
            // The first PAIR rows share a line, so UP/DOWN treat them as one row and LEFT/RIGHT switch between them.
            MenuNav.UP, MenuNav.DOWN -> {
                if (cursor < pairCount) lastPair = cursor
                val order = displayOrder
                val at = order.indexOf(if (cursor < pairCount) 0 else cursor).coerceAtLeast(0)
                val to = order[(at + (if (n == MenuNav.UP) -1 else 1) + order.size) % order.size]
                cursor = if (to == 0 && pairCount > 0) lastPair else to
            }
            MenuNav.LEFT -> if (cursor < pairCount) { cursor = 0; lastPair = 0 } else stepOption(list.getOrNull(cursor), false)
            MenuNav.RIGHT -> if (cursor < pairCount) { cursor = 1; lastPair = 1 } else stepOption(list.getOrNull(cursor), true)
            MenuNav.BACK -> if (expanded != null) collapse() else close()
            MenuNav.SELECT -> list.getOrNull(cursor)?.let { activate(it) }
        }
    }

    /** LEFT / RIGHT on the setting rows: RIGHT = same as selecting; LEFT = previous value (an on/off row flips either way). */
    private fun stepOption(row: MenuRowModel?, forward: Boolean) {
        when (row) {
            MenuRowModel.Option -> if (forward) activate(row) else option?.let {
                val ok = runCatching { it.cycleOptionBack() }.getOrDefault(false)
                revision++
                if (ok) status = "${it.optionLabel}: ${it.optionValue()}"
            }
            MenuRowModel.Toggle, MenuRowModel.Toggle2 -> activate(row)
            MenuRowModel.Performance -> stepPerformance(if (forward) 1 else -1, wrap = false)
            MenuRowModel.Brightness -> brightnessStep?.let { setBrightnessStep(it + if (forward) 1 else -1) }
            else -> {}
        }
    }

    fun select(index: Int) { if (isOpen && capturing) cancelCapture(); if (isOpen) { cursor = index.coerceIn(0, rows.lastIndex); nav(MenuNav.SELECT) } }

    private fun activate(row: MenuRowModel) {
        when (row) {
            is MenuRowModel.Top -> if (isDisabled(row.action)) status = stateUnavailableReason.orEmpty()
            else if (row.action == MenuAction.FAST_FORWARD) { close(); onFastForward() }
            else if (row.action == MenuAction.SAVE_STATE || row.action == MenuAction.LOAD_STATE) doState(row.action == MenuAction.SAVE_STATE)
            else if (expanded == row.action) collapse() else {
                expanded = row.action; status = ""
                cursor = rowIndex(row.action) + 1
            }
            is MenuRowModel.Confirm -> if (row.yes) { status = "Closing..."; val s = session; close(); s.close() } else collapse()
            is MenuRowModel.Slot -> doState(expanded == MenuAction.SAVE_STATE, row.slot)
            is MenuRowModel.Bind -> {
                val pad = row.pad
                capturingPad = pad; status = "Press a button for ${pad.name}"; armTimeout()
                if (mapping.liveCapture) mapping.beginCapture(pad) { ok ->
                    if (capturingPad == pad) { capturingPad = null; revision++; status = if (ok) "Bound ${pad.name}" else "Cancelled" }
                }
            }
            is MenuRowModel.Hot -> {
                val act = row.action
                capturingHotkey = act; heldCombo.clear(); comboPeak = emptySet(); status = "Hold buttons, then release"; armTimeout()
                if (hotkeys.liveCapture) hotkeys.beginCapture(act) { ok ->
                    if (capturingHotkey == act) { capturingHotkey = null; revision++; status = if (ok) "Hotkey set" else "Cancelled" }
                }
            }
            MenuRowModel.Undo -> {
                status = "Restoring..."
                worker.execute {
                    val ok = runCatching { (session as? StateUndoSupport)?.undoSave(com.noryan.nebulos.api.NebulosCoreHost.QUICK_SLOT) == true }.getOrDefault(false)
                    main.post {
                        revision++; refreshUndo(); cursor = 0
                        status = if (ok) "Previous save restored (Load State to use it)" else "Nothing to undo"
                    }
                }
            }
            MenuRowModel.Option -> option?.let {
                val ok = runCatching { it.cycleOption() }.getOrDefault(false)
                revision++
                status = if (ok) "${it.optionLabel}: ${it.optionValue()}" else "Could not change ${it.optionLabel}"
            }
            MenuRowModel.Toggle -> toggle?.let {
                val ok = runCatching { it.toggle() }.getOrDefault(false)
                revision++
                status = if (ok) toggleText.orEmpty() else "Could not change ${it.toggleLabel}"
            }
            MenuRowModel.Toggle2 -> toggle2?.let {
                val ok = runCatching { it.secondToggle() }.getOrDefault(false)
                revision++
                status = if (ok) toggle2Text.orEmpty() else "Could not change ${it.secondToggleLabel}"
            }
            MenuRowModel.Brightness -> brightnessStep?.let { setBrightnessStep((it + 1) % BRIGHTNESS_STEPS.size) }
            MenuRowModel.Performance -> stepPerformance(1, wrap = true)
            MenuRowModel.Reset -> { if (expanded == MenuAction.SET_HOTKEYS) hotkeys.resetToDefaults() else mapping.resetToDefaults(); revision++; status = "Reset to defaults" }
            MenuRowModel.ClearHotkey -> {}
        }
    }

    /** There is a single save state: Save/Load State act directly on the one slot. */
    private fun doState(saving: Boolean, slot: Int = com.noryan.nebulos.api.NebulosCoreHost.QUICK_SLOT) {
        if (isDisabled(if (saving) MenuAction.SAVE_STATE else MenuAction.LOAD_STATE)) { status = stateUnavailableReason.orEmpty(); return }
        // Saving minimizes the menu at once; the game stays paused until the state is written, then the result is a banner.
        if (saving) close(resume = false) else status = "Loading..."
        worker.execute {
            val ok = runCatching { if (saving) session.saveStateKeepingUndo(slot) else session.loadState(slot) }.getOrDefault(false)
            main.post {
                revision++; if (saving) refreshUndo()
                if (saving) {
                    if (ok && slot == com.noryan.nebulos.api.NebulosCoreHost.QUICK_SLOT) onQuickSaved?.invoke()
                    if (!isOpen && wasPausedByUs) { wasPausedByUs = false; session.resume() }
                    notice(if (ok) "State saved" else "Save failed")
                } else if (ok) close()
                else status = "No saved state"
            }
        }
    }

    private fun cancelCapture() {
        val was = capturing
        capturingPad = null; capturingHotkey = null; heldCombo.clear(); status = ""
        main.removeCallbacks(timeout)
        if (was) { mapping.cancelCapture(); hotkeys.cancelCapture() }
    }

    private val timeout = Runnable { if (capturing) { cancelCapture(); status = "Capture timed out" } }
    private fun armTimeout() { main.removeCallbacks(timeout); main.postDelayed(timeout, CAPTURE_TIMEOUT_MS) }

    // ---- canonical (Pad) navigation: A = select, B = back by the handheld's own labels -----------------------
    private var repeatPad: Pad? = null
    private val repeater = object : Runnable {
        override fun run() { val p = repeatPad ?: return; padNav(p); main.postDelayed(this, REPEAT_MS) }
    }

    private fun padNav(p: Pad) = when (p) {
        Pad.DPAD_UP, Pad.LS_UP -> nav(MenuNav.UP)
        Pad.DPAD_DOWN, Pad.LS_DOWN -> nav(MenuNav.DOWN)
        Pad.DPAD_LEFT, Pad.LS_LEFT -> nav(MenuNav.LEFT)
        Pad.DPAD_RIGHT, Pad.LS_RIGHT -> nav(MenuNav.RIGHT)
        else -> {}
    }

    /**
     * Navigation from canonical pad events (what [com.noryan.nebulos.api.input.InputRouter.menuPadSink] delivers):
     * D-pad / left stick move, A selects, B backs out, X clears the focused hotkey. UP/DOWN auto-repeat while held.
     */
    fun onPad(pad: Pad, pressed: Boolean) {
        if (!isOpen) return
        if (!pressed) { if (repeatPad == pad) { repeatPad = null; main.removeCallbacks(repeater) }; return }
        when (pad) {
            Pad.A -> nav(MenuNav.SELECT)
            Pad.B -> nav(MenuNav.BACK)
            Pad.X -> (rows.getOrNull(cursor) as? MenuRowModel.Hot)?.let { hotkeys.clear(it.action); revision++; status = "Cleared" }
            Pad.DPAD_UP, Pad.LS_UP, Pad.DPAD_DOWN, Pad.LS_DOWN -> {
                padNav(pad); repeatPad = pad; main.removeCallbacks(repeater); main.postDelayed(repeater, REPEAT_DELAY_MS)
            }
            else -> padNav(pad)
        }
    }

    /** Feed every key event while the menu is open. Returns true if consumed (always true while open). */
    fun onKeyEvent(e: KeyEvent): Boolean {
        if (!isOpen) return false
        val down = e.action == KeyEvent.ACTION_DOWN
        capturingPad?.let { pad ->
            if (e.keyCode == KeyEvent.KEYCODE_BACK && down) { cancelCapture(); return true }
            if (down && e.repeatCount == 0 && mapping.bind(pad, e)) { capturingPad = null; mapping.cancelCapture(); revision++; status = "Bound ${pad.name}" }
            return true
        }
        capturingHotkey?.let { act ->
            if (e.keyCode == KeyEvent.KEYCODE_BACK && down) { cancelCapture(); return true }
            if (down) { heldCombo.add(e.keyCode); comboPeak = comboPeak + e.keyCode }
            else {
                heldCombo.remove(e.keyCode)
                if (heldCombo.isEmpty() && comboPeak.isNotEmpty()) {
                    hotkeys.assign(act, comboPeak); hotkeys.cancelCapture(); comboPeak = emptySet(); capturingHotkey = null; revision++; status = "Hotkey set"
                }
            }
            return true
        }
        if (!down) return true
        when (e.keyCode) {
            KeyEvent.KEYCODE_DPAD_UP -> nav(MenuNav.UP)
            KeyEvent.KEYCODE_DPAD_DOWN -> nav(MenuNav.DOWN)
            KeyEvent.KEYCODE_DPAD_LEFT -> nav(MenuNav.LEFT)
            KeyEvent.KEYCODE_DPAD_RIGHT -> nav(MenuNav.RIGHT)
            KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_DPAD_CENTER, KeyEvent.KEYCODE_ENTER -> if (e.repeatCount == 0) nav(MenuNav.SELECT)
            KeyEvent.KEYCODE_BUTTON_B, KeyEvent.KEYCODE_BACK, KeyEvent.KEYCODE_ESCAPE -> if (e.repeatCount == 0) nav(MenuNav.BACK)
            KeyEvent.KEYCODE_BUTTON_MODE, KeyEvent.KEYCODE_HOME -> if (e.repeatCount == 0) close()
        }
        return true
    }

    /** Joystick/hat navigation + analog capture. Returns true if consumed. */
    fun onMotionEvent(e: MotionEvent): Boolean {
        if (!isOpen) return false
        if (e.source and android.view.InputDevice.SOURCE_JOYSTICK == 0) return false
        capturingPad?.let { pad -> if (mapping.bind(pad, e)) { capturingPad = null; mapping.cancelCapture(); revision++; status = "Bound ${pad.name}" }; return true }
        if (capturing) return true
        val y = if (Math.abs(e.getAxisValue(MotionEvent.AXIS_HAT_Y)) > 0.5f) e.getAxisValue(MotionEvent.AXIS_HAT_Y) else e.getAxisValue(MotionEvent.AXIS_Y)
        val now = android.os.SystemClock.uptimeMillis()
        if (Math.abs(y) > 0.6f && now - lastAxisNav > 180) { lastAxisNav = now; nav(if (y < 0) MenuNav.UP else MenuNav.DOWN) }
        else if (Math.abs(y) < 0.3f) lastAxisNav = 0
        return true
    }

    companion object {
        const val CAPTURE_TIMEOUT_MS = 12_000L
        private const val REPEAT_DELAY_MS = 350L
        private const val REPEAT_MS = 90L
        /** Row order. The first two ([PAIR]) are drawn side by side on one line: Load State (left), Save State (right). */
        val TOP = listOf(MenuAction.LOAD_STATE, MenuAction.SAVE_STATE, MenuAction.FAST_FORWARD, MenuAction.CHANGE_CONTROLLER_MAPPING, MenuAction.CLOSE_GAME)
        const val PAIR = 2
        val BRIGHTNESS_STEPS = listOf(10, 50, 90)
        fun title(a: MenuAction) = when (a) {
            MenuAction.CLOSE_GAME -> "Close Game"
            MenuAction.CHANGE_CONTROLLER_MAPPING -> "Change Controller Mapping"
            MenuAction.SAVE_STATE -> "Save State"
            MenuAction.LOAD_STATE -> "Load State"
            MenuAction.SET_HOTKEYS -> "Set Hotkeys"
            MenuAction.FAST_FORWARD -> "Fast Forward (hold)"
        }
    }
}
