package com.noryan.nebulos.core.longshot;

/** JNI side of longshot-android/glue/glue.c (libls_glue.so): the working folder, the log file and the graphics driver, before the game's main. */
public final class LongshotNative {
    private LongshotNative() {}
    public static native boolean prepare(String gameDir, String logPath, String hookDir, String driverDir, String driverName);
}
