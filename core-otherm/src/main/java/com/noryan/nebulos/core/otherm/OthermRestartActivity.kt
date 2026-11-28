package com.noryan.nebulos.core.otherm

import android.app.Activity
import android.content.Intent
import android.os.Bundle
import android.os.Process

/** Restarts the game for its own "Reset game": runs in a process of its own, ends the game's process (its saves are written) and starts it again. */
class OthermRestartActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val pid = intent.getIntExtra(EXTRA_PID, -1)
        if (pid > 0) Process.killProcess(pid)
        val game = intent.getParcelableExtra(EXTRA_GAME, Intent::class.java)
        if (game != null) startActivity(game.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_CLEAR_TASK))
        finish()
        Runtime.getRuntime().exit(0)
    }

    companion object {
        const val EXTRA_PID = "pid"
        const val EXTRA_GAME = "game"
    }
}
