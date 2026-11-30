package com.noryan.nebulos.core.tmc;

/** JNI side of minish-src/nebulos/build.cpp (libtmcbuild.so): the game's program, from the player's ROM. */
public final class TmcBuilder {
    private TmcBuilder() {}
    /** Null when {@code out} was made; otherwise why not. Takes some seconds; never call on the main thread. */
    public static native String build(String rom, String symbols, String reviewed, String include, String work, String engine, String out);
}
