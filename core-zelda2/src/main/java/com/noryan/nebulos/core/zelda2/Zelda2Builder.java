package com.noryan.nebulos.core.zelda2;

/** JNI side of zelda2-src/nebulos/build.c (libzelda2build.so): the game's program, from the player's ROM. */
public final class Zelda2Builder {
    private Zelda2Builder() {}
    /** Null when {@code out} was made; otherwise why not. Takes a few seconds; never call on the main thread. */
    public static native String build(String rom, String config, String seeds, String include, String table, String work, String engine, String out);
}
