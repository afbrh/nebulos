package com.noryan.nebulos.core.corruption;

/** JNI side of the SDL virtual gamepad (runtime/src/platform/android/nebulos_vpad.c, built into libmp3_main.so). Indices are SDL_GamepadButton / SDL_GamepadAxis. */
public final class CorruptionPad {
    private CorruptionPad() {}
    public static native void nativeStart();
    public static native void nativeButton(int sdlButton, boolean down);
    public static native void nativeAxis(int sdlAxis, int value);
    public static native void nativeReleaseAll();
}
