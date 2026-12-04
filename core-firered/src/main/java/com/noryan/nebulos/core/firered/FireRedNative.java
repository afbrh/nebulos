package com.noryan.nebulos.core.firered;

/**
 * JNI side of firered-src/nebulos/nebulos_bridge.cpp (in libfirered_main.so): the SDL2 virtual game controller (indices are SDL_GameControllerButton /
 * SDL_GameControllerAxis), pause, quit, the view and save states.
 */
public final class FireRedNative {
    private FireRedNative() {}
    public static native void nativeStart();
    public static native void nativeButton(int sdlButton, boolean down);
    public static native void nativeAxis(int sdlAxis, int value);
    public static native void nativeReleaseAll();
    public static native void nativeSetPaused(boolean paused);
    public static native void nativeQuit();
    public static native void nativeSetView(boolean fourThree);
    /** Blocks until the game thread has saved (or loaded) the state; false when it could not. Never call on the main thread. */
    public static native boolean nativeState(String path, boolean save);
}
