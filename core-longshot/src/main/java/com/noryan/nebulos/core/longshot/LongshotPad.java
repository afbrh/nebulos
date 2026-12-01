package com.noryan.nebulos.core.longshot;

/** JNI side of the SDL virtual gamepad (longshot-android/glue/vpad.c, built into libls_glue.so). Indices are SDL_GamepadButton / SDL_GamepadAxis. */
public final class LongshotPad {
    private LongshotPad() {}
    public static native void nativeStart();
    public static native void nativeButton(int sdlButton, boolean down);
    public static native void nativeAxis(int sdlAxis, int value);
    public static native void nativeReleaseAll();
}
