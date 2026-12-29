// The Nova's performance mode (Normal / Standard / High). Retroid's quick tile writes this system property, and their
// root service (/system/bin/pservice) applies its own CPU, memory and graphics minimums for it within a second.
// Java cannot write system properties, so it is done here. The Nova runs SELinux permissive, which lets an app do it.
#include <jni.h>
#include <sys/system_properties.h>

#define MODE_PROP "persist.vendor.debug.mode"

JNIEXPORT jstring JNICALL Java_com_noryan_nebulos_api_GpuSpeed_nativeGet(JNIEnv *env, jobject self) {
    (void)self;
    char value[PROP_VALUE_MAX] = "";
    __system_property_get(MODE_PROP, value);
    return (*env)->NewStringUTF(env, value);
}

JNIEXPORT jboolean JNICALL Java_com_noryan_nebulos_api_GpuSpeed_nativeSet(JNIEnv *env, jobject self, jstring mode) {
    (void)self;
    const char *value = (*env)->GetStringUTFChars(env, mode, NULL);
    if (!value) return JNI_FALSE;
    int r = __system_property_set(MODE_PROP, value);
    (*env)->ReleaseStringUTFChars(env, mode, value);
    return r == 0 ? JNI_TRUE : JNI_FALSE;
}
