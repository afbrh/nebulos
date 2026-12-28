package com.noryan.nebulos.recomp

import android.app.Activity
import android.view.SurfaceView
import android.view.View
import android.view.ViewGroup

/**
 * A 16:9 game on a taller screen: its drawing surface takes the screen's width and 9/16 of that in height, at the top,
 * so all of the black is below the picture. Call after the game's surface exists (after SDLActivity.onCreate).
 */
object TopPicture {
    @JvmStatic
    fun apply(activity: Activity) {
        val content = activity.findViewById<ViewGroup>(android.R.id.content) ?: return
        content.addOnLayoutChangeListener { v, _, _, _, _, _, _, _, _ -> fit(v) }
        content.post { fit(content) }
    }

    private fun fit(content: View) {
        val surface = find(content) ?: return
        val height = content.width * 9 / 16
        val lp = surface.layoutParams ?: return
        if (height <= 0 || height >= content.height || lp.height == height) return
        lp.height = height
        surface.post { surface.layoutParams = lp }
    }

    private fun find(v: View): SurfaceView? {
        if (v is SurfaceView) return v
        if (v is ViewGroup) for (i in 0 until v.childCount) find(v.getChildAt(i))?.let { return it }
        return null
    }
}
