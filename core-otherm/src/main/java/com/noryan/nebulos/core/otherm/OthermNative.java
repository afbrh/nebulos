package com.noryan.nebulos.core.otherm;

/** Nebulos's calls into libotherm_main.so (otherm-src/runtime/src/android/nebulos_bridge.cpp). */
final class OthermNative {
    private OthermNative() {}

    /** The Nebulos menu is up: the game stands still (its time, sound and input too). */
    static native void nativeHostPause(boolean paused);

    /** Saves (or loads) the state of slot {@code slot}; the game runs until it can. False when it failed or did not happen in time. Blocks: never on the main thread. */
    static native boolean nativeState(int slot, boolean load);

    /** Unpacks sys/ and files/ of the disc image open at {@code fd} (closed here) into {@code outDir}. Null, or why it failed. Blocks. */
    static native String nativeExtract(int fd, String outDir);

    /** How far {@link #nativeExtract} is, 0 to 1; negative while not known. */
    static native float nativeExtractProgress();
}
