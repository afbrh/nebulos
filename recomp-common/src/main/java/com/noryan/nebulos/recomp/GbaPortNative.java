package com.noryan.nebulos.recomp;

/** The app's side of the GBA Metroid ports (mzm, mfusion: port/src/host_sdl.c under NEBULOS). Each core runs in its own process with its own library. */
public final class GbaPortNative {
    private GbaPortNative() {}
    /** Holds the game between two frames while the Nebulos menu is open. */
    public static native void nativeSetPaused(boolean paused);
    /** Writes (save) or restores the port's save state at [path]; waits for the game thread (3 s). */
    public static native boolean nativeState(String path, boolean save);
}
