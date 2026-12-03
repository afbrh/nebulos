#include <android/native_activity.h>
#include <android/log.h>
#include <dlfcn.h>
#include <stdio.h>

/* NativeActivity's entry: hands over to the game library the Mac builder staged (files/sotc/game/libps2EntryRunner.so). */
void ANativeActivity_onCreate(ANativeActivity *activity, void *savedState, size_t savedStateSize) {
    char path[1024];
    snprintf(path, sizeof path, "%s/sotc/game/libps2EntryRunner.so", activity->internalDataPath);
    void *lib = dlopen(path, RTLD_NOW | RTLD_GLOBAL);
    if (!lib) {
        __android_log_print(ANDROID_LOG_ERROR, "sotc_loader", "the game library is not there: %s", dlerror());
        return;
    }
    void (*entry)(ANativeActivity *, void *, size_t) = (void (*)(ANativeActivity *, void *, size_t))dlsym(lib, "ANativeActivity_onCreate");
    if (!entry) {
        __android_log_print(ANDROID_LOG_ERROR, "sotc_loader", "no ANativeActivity_onCreate in the game library");
        return;
    }
    entry(activity, savedState, savedStateSize);
}
