package com.noryan.nebulos.core.otherm;

/** Nebulos's calls into libotherm_main.so, which the device builds ([OthermBuild]); (otherm-src/runtime/src/android/nebulos_bridge.cpp). */
final class OthermNative {
    private OthermNative() {}

    /** The Nebulos menu is up: the game stands still (its time, sound and input too). */
    static native void nativeHostPause(boolean paused);

    /** Saves (or loads) the state of slot {@code slot}; the game runs until it can. False when it failed or did not happen in time. Blocks: never on the main thread. */
    static native boolean nativeState(int slot, boolean load);
}
