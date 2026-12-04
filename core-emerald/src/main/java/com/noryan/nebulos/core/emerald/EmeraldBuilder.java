package com.noryan.nebulos.core.emerald;

/** JNI side of emerald-src/nebulos/build.cpp (libemeraldbuild.so): the game's program, from the player's ROM. */
public final class EmeraldBuilder {
    private EmeraldBuilder() {}
    /** Null when {@code out} was made; otherwise why not. Takes some seconds; never call on the main thread. */
    public static native String build(String rom, String gameToml, String include, String work, String engine, String out);
}
