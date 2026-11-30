package com.noryan.nebulos.core.zelda2;

/**
 * JNI side of zelda2-src/nebulos/nebulos_bridge.c (in libzelda2_main.so): the SDL2 virtual game controller (indices are SDL_GameControllerButton /
 * SDL_GameControllerAxis), the NES's second controller, pause, and save states.
 */
public final class Zelda2Native {
    private Zelda2Native() {}
    public static native void nativeStart();
    /** The game's working folder; before the game starts. */
    public static native void nativeSetFolder(String path);
    public static native void nativeButton(int sdlButton, boolean down);
    public static native void nativeAxis(int sdlAxis, int value);
    /** Held buttons of the second NES controller: 0x80 A, 0x08 Up. */
    public static native void nativePad2(int bits);
    public static native void nativeReleaseAll();
    public static native void nativeSetPaused(boolean paused);
    /** Blocks until the game thread has saved (or loaded) the state; false when it could not. Never call on the main thread. */
    public static native boolean nativeState(String path, boolean save);
}
