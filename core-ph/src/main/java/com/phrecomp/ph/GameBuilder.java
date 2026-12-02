package com.phrecomp.ph;

/**
 * The on-device game builder in libphbuild.so (ph-src frontend/src/android_build.cpp, GPL-3.0, from phantom-hourglass-recomp):
 * recompiles the player's ROM to C and compiles it with TinyCC. The class and method names are fixed by the native code.
 */
public final class GameBuilder {
    private GameBuilder() {}

    /** Returns null when done, else a message for the player. Blocking. */
    public static native String build(String rom, String assets, String out, String work, String keepC, boolean compile);

    /** 0-100 while build() runs. */
    public static native int progress();
}
