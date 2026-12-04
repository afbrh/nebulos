package com.noryan.nebulos.core.ssb;

/**
 * JNI side of BattleShip: setButton / setAxis (the SDL2 virtual game controller, port/android_touch_overlay.cpp, in the game's libssb_main.so; indices are
 * SDL_GameControllerButton / SDL_GameControllerAxis) and extractO2R (Torch, in libtorch_runner.so, which holds no game code).
 */
public final class SsbNative {
    private SsbNative() {}
    public static native void setButton(int sdlButton, boolean down);
    public static native void setAxis(int sdlAxis, int value);
    public static native void toggleMenu();
    public static native boolean isMenuVisible();

    private static boolean torchLoaded;
    /** Loads libtorch_runner.so (the ROM converter) once. */
    public static synchronized void loadTorch() {
        if (!torchLoaded) { System.loadLibrary("torch_runner"); torchLoaded = true; }
    }
    /** Heavy: call from a background thread. 0 on success. [srcDir] holds config.yml + yamls/, the result is [dstDir]/BattleShip.o2r. */
    public static native int extractO2R(String romPath, String srcDir, String dstDir);
}
