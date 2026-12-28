package com.noryan.nebulos.shared

/** Tells the host to show or hide the phone's status bar (clock and indicators). iOS shows it only while the Settings or the in-game menu is open; elsewhere it does nothing. */
val LocalStatusBar = androidx.compose.runtime.staticCompositionLocalOf<(Boolean) -> Unit> { {} }
