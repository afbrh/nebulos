package com.noryan.nebulos.core.sotc

/** JNI into libps2EntryRunner.so (ps2_android_nebulos.cpp in celosia-src), which the Mac builder stages. Calls fail with UnsatisfiedLinkError while it is not there. */
object SotcNative {
    // The library is loaded by SotcActivity (StagedGameLibrary.load, which registers it for JNI name lookup before NativeActivity's loader opens the same file).

    /** Native -> Java events: 0 = the game is up. Set by the activity. */
    @Volatile var listener: ((Int, String) -> Unit)? = null

    @JvmStatic fun onEvent(kind: Int, text: String) { listener?.invoke(kind, text) }

    @JvmStatic external fun nativeDataReady(ok: Boolean)
    @JvmStatic external fun nativeSurfaceCreated(surface: android.view.Surface)
    @JvmStatic external fun nativeSurfaceDestroyed()
    @JvmStatic external fun nativeSetPaused(paused: Boolean)
    @JvmStatic external fun nativeButton(mask: Int, down: Boolean)
    @JvmStatic external fun nativeAxis(index: Int, value: Float)
    @JvmStatic external fun nativeReleaseAll()
}
