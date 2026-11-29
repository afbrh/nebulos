package org.oracles;

/**
 * Nebulos' calls into the game (oracles-src src/platform/nebulos.c). The class and method names are fixed by the native code. Safe from any thread
 * once the game's library is loaded.
 */
public final class NebulosBridge {
    private NebulosBridge() {}

    /** The menu holds the game. */
    public static native void setMenuOpen(boolean open);

    /** Ask for a state to be written to, or read from, nebulos/state_1 in the game's folder; then poll stateResult. */
    public static native void saveState();
    public static native void loadState();
    public static native void cancelState();
    /** 0 still going, 1 done, -1 failed. */
    public static native int stateResult();

    /** Save and end the game. */
    public static native void quit();

    /** The menu's choices: the 4:3 view, 2 or 4 item buttons, text that appears a line at a time. */
    public static native void configure(boolean fourThree, int itemButtons, boolean fastText);
}
