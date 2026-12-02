package com.noryan.nebulos.core.otherm;

import android.content.Context;
import android.view.SurfaceHolder;

import com.noryan.recompsdl.SDLSurface;

/** SDL's drawing surface, telling the game's renderer when it can draw: it presents only while the surface is usable, and SDL's own Java has no hook for that. */
public class OthermSurface extends SDLSurface {
    private static native void nativeSetSurfaceReady(boolean ready);

    public OthermSurface(Context context) {
        super(context);
    }

    @Override
    public void surfaceDestroyed(SurfaceHolder holder) {
        nativeSetSurfaceReady(false);  // before SDL pauses the game
        super.surfaceDestroyed(holder);
    }

    @Override
    public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        super.surfaceChanged(holder, format, width, height);
        if (mIsSurfaceReady) nativeSetSurfaceReady(true);
    }
}
