package com.noryan.nebulos.core.metroid1;

/**
 * JNI side of metroid1-src/nebulos/nebulos_bridge.c (in libmetroid1_main.so): the SDL2 virtual game controller (indices are SDL_GameControllerButton /
 * SDL_GameControllerAxis), pause, and save states.
 */
public final class Metroid1Native {
    private Metroid1Native() {}
    public static native void nativeStart();
    /** The game's working folder; before the game starts. */
    public static native void nativeSetFolder(String path);
    public static native void nativeButton(int sdlButton, boolean down);
    public static native void nativeAxis(int sdlAxis, int value);
    public static native void nativeReleaseAll();
    public static native void nativeSetPaused(boolean paused);
    /** Blocks until the game thread has saved (or loaded) the state; false when it could not. Never call on the main thread. */
    public static native boolean nativeState(String path, boolean save);
}
