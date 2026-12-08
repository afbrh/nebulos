package com.noryan.nebulos.api.menu

import android.app.Activity
import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.View
import android.view.ViewGroup
import androidx.compose.ui.platform.ComposeView
import androidx.compose.ui.platform.ViewCompositionStrategy
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.LifecycleOwner
import androidx.lifecycle.LifecycleRegistry
import androidx.lifecycle.setViewTreeLifecycleOwner
import androidx.savedstate.SavedStateRegistry
import androidx.savedstate.SavedStateRegistryController
import androidx.savedstate.SavedStateRegistryOwner
import androidx.savedstate.setViewTreeSavedStateRegistryOwner
import com.noryan.nebulos.api.CoreSession
import com.noryan.nebulos.api.System
import com.noryan.nebulos.api.input.InputRouter
import com.noryan.nebulos.api.input.PadSink

/**
 * Hosts the shared in-game menu over an Activity. Create with [NebulosMenu.attach]; then from the Activity:
 *   override fun dispatchKeyEvent(e) = menu.dispatchKeyEvent(e) || (InputRouter...) || super...
 *   override fun dispatchGenericMotionEvent(e) = menu.dispatchGenericMotionEvent(e) || ...
 */
class NebulosMenuHost internal constructor(
    val activity: Activity,
    val model: MenuModel,
    /**
     * Key codes that open the menu while closed (also callable via [toggle] from the hotkey manager). Only Back by
     * default: it opens on key DOWN (so the emulator never sees the press) and every Back event is consumed.
     */
    var openKeyCodes: Set<Int> = setOf(KeyEvent.KEYCODE_BACK),
    /** Non-null when attached with an [InputRouter] gate: menu navigation then follows canonical Pad events. */
    private val router: InputRouter? = null,
) {
    internal lateinit var view: ComposeView
    private var owner: SelfOwner? = null

    val isOpen get() = model.isOpen
    fun open() = activity.runOnUiThread { show(); model.open() }
    fun close() = activity.runOnUiThread { model.close() }
    fun toggle() = if (model.isOpen) close() else open()

    private fun show() { view.visibility = View.VISIBLE }

    /** Call first in Activity.dispatchKeyEvent. Returns true if consumed (always, while the menu is open). */
    fun dispatchKeyEvent(e: KeyEvent): Boolean {
        if (e.keyCode == KeyEvent.KEYCODE_BACK) lastBackKeyMs = android.os.SystemClock.uptimeMillis()
        if (model.isOpen) {
            // Canonical path: gamepad keys go through the router (profile + user mapping) and arrive as Pad events
            // (A select / B back by the handheld's own labels). BACK/ESC and non-gamepad sources (keyboard, adb) stay raw.
            val r = router
            if (r != null && e.keyCode != KeyEvent.KEYCODE_BACK && e.keyCode != KeyEvent.KEYCODE_ESCAPE && !model.capturingRaw) {
                if (r.onKeyEvent(e, model.system) || e.source and GAMEPAD_SOURCES != 0) return true
            }
            return model.onKeyEvent(e)
        }
        if (e.keyCode in openKeyCodes) { if (e.action == KeyEvent.ACTION_DOWN && e.repeatCount == 0) open(); return true }
        return false
    }

    /** Uptime of the latest Back KEY event seen here; lets the predictive-back callback ignore the same press. */
    @Volatile internal var lastBackKeyMs = -10_000L
    private var backCallback: Any? = null

    /**
     * Android 13+ back (gesture, predictive back, or a Back key the activity did not consume) must also open this menu
     * and never reach the emulator's own back handling: a PRIORITY_OVERLAY callback outranks every Activity /
     * androidx OnBackPressedDispatcher callback. Skipped when the Back KEY was just handled (no double toggle).
     */
    internal fun registerBackCallback() {
        if (android.os.Build.VERSION.SDK_INT < 33 || backCallback != null) return
        val cb = android.window.OnBackInvokedCallback {
            if (android.os.SystemClock.uptimeMillis() - lastBackKeyMs < BACK_DEDUPE_MS) return@OnBackInvokedCallback
            lastBackKeyMs = android.os.SystemClock.uptimeMillis()
            com.noryan.nebulos.api.ui.NebulosUi.forActivity(activity)?.takeIf { it.isErrorShowing }?.let {
                it.onErrorPad(com.noryan.nebulos.api.Pad.BACK, true); return@OnBackInvokedCallback
            }
            if (model.isOpen) model.nav(MenuNav.BACK) else open()
        }
        backCallback = cb
        activity.onBackInvokedDispatcher.registerOnBackInvokedCallback(android.window.OnBackInvokedDispatcher.PRIORITY_OVERLAY, cb)
    }

    private fun unregisterBackCallback() {
        if (android.os.Build.VERSION.SDK_INT < 33) return
        (backCallback as? android.window.OnBackInvokedCallback)?.let { activity.onBackInvokedDispatcher.unregisterOnBackInvokedCallback(it) }
        backCallback = null
    }

    /** Call first in Activity.dispatchGenericMotionEvent. */
    fun dispatchGenericMotionEvent(e: MotionEvent): Boolean {
        if (!model.isOpen) return false
        val r = router
        if (r != null && !model.capturingRaw && e.source and InputDevice.SOURCE_JOYSTICK != 0) { r.onMotionEvent(e, model.system); return true }
        return model.onMotionEvent(e)
    }

    /** Call from Activity.onDestroy. */
    fun detach() {
        unregisterBackCallback()
        (view.parent as? ViewGroup)?.removeView(view)
        owner?.destroy()
        if (model.isOpen) model.close()
        router?.menuPadSink = null
        NebulosMenu.hosts.remove(activity)
    }

    private companion object {
        const val BACK_DEDUPE_MS = 500L
        const val GAMEPAD_SOURCES = InputDevice.SOURCE_GAMEPAD or InputDevice.SOURCE_JOYSTICK or InputDevice.SOURCE_DPAD
    }

    internal fun install(owner: SelfOwner?) {
        this.owner = owner
        model.onDismiss = { view.visibility = View.GONE }
    }

    /** Minimal lifecycle/savedstate owner so Compose works inside non-ComponentActivity (Java/SDL/Qt) activities. */
    internal class SelfOwner : LifecycleOwner, SavedStateRegistryOwner {
        private val lc = LifecycleRegistry(this)
        private val ssc = SavedStateRegistryController.create(this)
        override val lifecycle: Lifecycle get() = lc
        override val savedStateRegistry: SavedStateRegistry get() = ssc.savedStateRegistry
        init { ssc.performRestore(null); lc.currentState = Lifecycle.State.RESUMED }
        fun destroy() { lc.currentState = Lifecycle.State.DESTROYED }
    }
}

object NebulosMenu {
    internal val hosts = java.util.WeakHashMap<Activity, NebulosMenuHost>()

    /** The host previously attached to [activity], if any (for the input layer's hotkey -> menu action). */
    @JvmStatic fun hostFor(activity: Activity): NebulosMenuHost? = hosts[activity]

    /**
     * One-line integration. Adds a ComposeView over the Activity content (works from Java/Kotlin, Compose or not).
     * [gate] = the InputRouter (MenuInputGate); [mapping]/[hotkeys] default to the SharedPreferences fallbacks.
     */
    @JvmStatic @JvmOverloads
    fun attach(
        activity: Activity,
        session: CoreSession,
        system: System,
        gate: MenuInputGate = NoopMenuInputGate,
        mapping: MappingBackend = if (gate is InputRouter) RouterMappingBackend(gate) else PrefsMappingBackend(activity),
        hotkeys: HotkeyBackend = if (gate is InputRouter) RouterHotkeyBackend(gate) else PrefsHotkeyBackend(activity),
    ): NebulosMenuHost {
        hosts[activity]?.detach()
        val model = MenuModel(session, system, mapping, hotkeys, gate)
        model.levels = DeviceLevels(activity)
        val router = gate as? InputRouter
        val host = NebulosMenuHost(activity, model, router = router)
        router?.menuPadSink = PadSink { pad, pressed -> model.onPad(pad, pressed) }
        val cv = ComposeView(activity)
        host.view = cv
        val self = if (activity is LifecycleOwner && activity is SavedStateRegistryOwner) null else NebulosMenuHost.SelfOwner()
        if (self != null) { cv.setViewTreeLifecycleOwner(self); cv.setViewTreeSavedStateRegistryOwner(self) }
        cv.setViewCompositionStrategy(ViewCompositionStrategy.DisposeOnViewTreeLifecycleDestroyed)
        cv.setContent { NebulosMenuContent(model) }
        cv.visibility = View.GONE
        cv.isFocusable = false
        host.install(self)
        activity.addContentView(cv, ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))
        hosts[activity] = host
        host.registerBackCallback()
        return host
    }
}

/** Volume (the media stream) and screen brightness of the device. Brightness is written to the system setting when Nebulos may write settings (Accreator allows it at install), otherwise only this window is dimmed. */
private class DeviceLevels(private val a: Activity) : SystemLevels {
    private val audio = a.getSystemService(android.media.AudioManager::class.java)
    private val stream = android.media.AudioManager.STREAM_MUSIC
    override fun volume(): Int = runCatching { audio.getStreamVolume(stream) * 100 / audio.getStreamMaxVolume(stream).coerceAtLeast(1) }.getOrDefault(0)
    override fun setVolume(percent: Int) { audio.setStreamVolume(stream, Math.round(percent * audio.getStreamMaxVolume(stream) / 100f), 0) }
    override fun brightness(): Int {
        val w = a.window.attributes.screenBrightness
        if (w >= 0f) return Math.round(w * 100)
        return runCatching { android.provider.Settings.System.getInt(a.contentResolver, android.provider.Settings.System.SCREEN_BRIGHTNESS) * 100 / 255 }.getOrDefault(50)
    }
    override fun setBrightness(percent: Int) {
        val f = percent.coerceIn(1, 100) / 100f
        val canWrite = android.provider.Settings.System.canWrite(a)
        if (canWrite) {
            val cr = a.contentResolver
            android.provider.Settings.System.putInt(cr, android.provider.Settings.System.SCREEN_BRIGHTNESS_MODE, android.provider.Settings.System.SCREEN_BRIGHTNESS_MODE_MANUAL)
            android.provider.Settings.System.putInt(cr, android.provider.Settings.System.SCREEN_BRIGHTNESS, Math.round(f * 255))
        }
        a.window.attributes = a.window.attributes.also { it.screenBrightness = if (canWrite) android.view.WindowManager.LayoutParams.BRIGHTNESS_OVERRIDE_NONE else f }
    }
}
