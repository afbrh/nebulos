// JNI glue between GbaNative.kt and the C interface in gbacore/nb_gba.h
#include <jni.h>
#include <string.h>
#include "../../../../gbacore/nb_gba.h"

#define FN(name) Java_com_noryan_nebulos_core_gba_GbaNative_##name

JNIEXPORT jlong JNICALL FN(open)(JNIEnv* env, jclass c, jstring rom, jstring saveDir) {
    const char* r = (*env)->GetStringUTFChars(env, rom, NULL);
    const char* s = (*env)->GetStringUTFChars(env, saveDir, NULL);
    NbGba* g = nb_open(r, s);
    (*env)->ReleaseStringUTFChars(env, rom, r);
    (*env)->ReleaseStringUTFChars(env, saveDir, s);
    return (jlong) (intptr_t) g;
}
JNIEXPORT void JNICALL FN(close)(JNIEnv* env, jclass c, jlong g) { nb_close((NbGba*) (intptr_t) g); }
JNIEXPORT jint JNICALL FN(width)(JNIEnv* env, jclass c, jlong g) { return nb_width((NbGba*) (intptr_t) g); }
JNIEXPORT jint JNICALL FN(height)(JNIEnv* env, jclass c, jlong g) { return nb_height((NbGba*) (intptr_t) g); }
JNIEXPORT jboolean JNICALL FN(isGba)(JNIEnv* env, jclass c, jlong g) { return nb_is_gba((NbGba*) (intptr_t) g) ? JNI_TRUE : JNI_FALSE; }
JNIEXPORT void JNICALL FN(runFrame)(JNIEnv* env, jclass c, jlong g, jint keys) { nb_run_frame((NbGba*) (intptr_t) g, (uint32_t) keys); }
/** Copies the last picture (width*height RGBA pixels) into [buf], a direct ByteBuffer. */
JNIEXPORT void JNICALL FN(video)(JNIEnv* env, jclass c, jlong g, jobject buf) {
    NbGba* n = (NbGba*) (intptr_t) g;
    void* dst = (*env)->GetDirectBufferAddress(env, buf);
    if (dst) memcpy(dst, nb_video(n), (size_t) nb_width(n) * nb_height(n) * 4);
}
JNIEXPORT jint JNICALL FN(audio)(JNIEnv* env, jclass c, jlong g, jshortArray out, jint maxFrames) {
    jshort* p = (*env)->GetShortArrayElements(env, out, NULL);
    int n = nb_audio((NbGba*) (intptr_t) g, p, maxFrames);
    (*env)->ReleaseShortArrayElements(env, out, p, 0);
    return n;
}
JNIEXPORT jboolean JNICALL FN(saveState)(JNIEnv* env, jclass c, jlong g, jstring path) {
    const char* s = (*env)->GetStringUTFChars(env, path, NULL);
    int ok = nb_save_state((NbGba*) (intptr_t) g, s);
    (*env)->ReleaseStringUTFChars(env, path, s);
    return ok ? JNI_TRUE : JNI_FALSE;
}
JNIEXPORT jboolean JNICALL FN(loadState)(JNIEnv* env, jclass c, jlong g, jstring path) {
    const char* s = (*env)->GetStringUTFChars(env, path, NULL);
    int ok = nb_load_state((NbGba*) (intptr_t) g, s);
    (*env)->ReleaseStringUTFChars(env, path, s);
    return ok ? JNI_TRUE : JNI_FALSE;
}
