// Full speed for the Adreno GPU (the Nova): KGSL power control off holds it at its top clock, on again gives it
// back to the governor. This is what libadrenotools' adrenotools_set_turbo does. It is a DEVICE-wide switch that
// outlives the process, so GpuSpeed.kt turns it off on pause and the launcher does so again when it resumes.
#include <fcntl.h>
#include <jni.h>
#include <stddef.h>
#include <sys/ioctl.h>
#include <unistd.h>

struct kgsl_setproperty { unsigned int type; void *value; size_t sizebytes; };
#define IOCTL_KGSL_SETPROPERTY _IOW(0x09, 0x32, struct kgsl_setproperty)
#define KGSL_PROP_PWRCTRL 0xE

JNIEXPORT jboolean JNICALL Java_com_noryan_nebulos_api_GpuSpeed_nativeSet(JNIEnv *env, jobject self, jboolean full) {
    (void)env, (void)self;
    unsigned int enable = full ? 0 : 1;
    struct kgsl_setproperty p = {KGSL_PROP_PWRCTRL, &enable, sizeof enable};
    int fd = open("/dev/kgsl-3d0", O_RDWR | O_CLOEXEC);
    if (fd < 0) return JNI_FALSE;
    int r = ioctl(fd, IOCTL_KGSL_SETPROPERTY, &p);
    close(fd);
    return r == 0 ? JNI_TRUE : JNI_FALSE;
}
