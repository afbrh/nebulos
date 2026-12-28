package com.noryan.nebulos.shared

/** What the iOS shell needs from the app: whether the status bar (clock and indicators) is shown. It is hidden except while the Settings or a game's menu is open. */
object IosChrome {
    /** Set by the Swift shell; called on the main thread with true while the status bar should show. */
    var listener: ((Boolean) -> Unit)? = null
    fun setStatusBarShown(on: Boolean) { listener?.invoke(on) }
    /** Set by the Swift shell: starts a Switch game (key "sshd", "las" or "eow") in landscape, inside this app's own process (SwitchHost.swift). */
    var switchListener: ((String) -> Unit)? = null
    fun launchSwitch(key: String) { switchListener?.invoke(key) }
}
