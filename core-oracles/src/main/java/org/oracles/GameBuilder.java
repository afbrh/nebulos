package org.oracles;

/**
 * The on-device game builder in liborabuild.so (oracles-src src/ondevice/build.cpp): translates the player's ROM to C and compiles it with TinyCC.
 * The class and method names are fixed by the native code.
 */
public final class GameBuilder {
    private GameBuilder() {}

    /**
     * Builds `out` (a shared library) from the ROM by the plan; `include` holds the headers, `engine` is the engine's library the result links to,
     * `source` a scratch path for the C. Returns null when done, else a message for the player. Blocking.
     */
    public static native String build(String rom, String plan, String include, String engine, String source, String out);
}
