package com.noryan.nebulos.core.gba

/** The C side (core-gba/src/main/cpp/nb_jni.c over gbacore/nb_gba.c: mGBA). [open] returns a handle, 0 when the file is not a Game Boy game. */
object GbaNative {
    init { System.loadLibrary("nebgba") }
    @JvmStatic external fun open(rom: String, saveDir: String): Long
    @JvmStatic external fun close(g: Long)
    @JvmStatic external fun width(g: Long): Int
    @JvmStatic external fun height(g: Long): Int
    @JvmStatic external fun isGba(g: Long): Boolean
    @JvmStatic external fun runFrame(g: Long, keys: Int)
    @JvmStatic external fun video(g: Long, buf: java.nio.ByteBuffer)
    @JvmStatic external fun audio(g: Long, out: ShortArray, maxFrames: Int): Int
    @JvmStatic external fun saveState(g: Long, path: String): Boolean
    @JvmStatic external fun loadState(g: Long, path: String): Boolean
}
