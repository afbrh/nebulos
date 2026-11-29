package com.noryan.nebulos.core.otherm;

/**
 * libotm_disc.so (otherm-src/tools/ondevice/disc_jni.cpp): unpacks the game from the player's disc image. A library of its own because the
 * game library is built from these files on the device, so it cannot be what unpacks them.
 */
final class OthermDisc {
    static {
        System.loadLibrary("nod");
        System.loadLibrary("otm_disc");
    }

    private OthermDisc() {}

    /** Unpacks sys/ and files/ of the disc image open at {@code fd} (closed here) into {@code outDir}. Null, or why it failed. Blocks. */
    static native String nativeExtract(int fd, String outDir);

    /** How far {@link #nativeExtract} is, 0 to 1; negative while not known. */
    static native float nativeExtractProgress();
}
