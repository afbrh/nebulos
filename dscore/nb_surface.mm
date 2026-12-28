// Kept apart from nb_gl.mm: CoreVideo's GL header and glad cannot be in one file.
#define GLES_SILENCE_DEPRECATION
#import <CoreVideo/CoreVideo.h>
#import <CoreVideo/CVOpenGLESTextureCache.h>
#import <OpenGLES/ES3/gl.h>
#import <OpenGLES/ES2/glext.h>
#include "nb_surface.h"

namespace {
struct Surface { CVOpenGLESTextureCacheRef cache; CVPixelBufferRef pixels; CVOpenGLESTextureRef texture; };
}

void *nb_surface_create(void *eagl_context, int width, int height, unsigned *gl_texture) {
    Surface *s = new Surface{};
    NSDictionary *attributes = @{ (id)kCVPixelBufferIOSurfacePropertiesKey : @{}, (id)kCVPixelBufferOpenGLESCompatibilityKey : @YES };
    if (CVOpenGLESTextureCacheCreate(kCFAllocatorDefault, nullptr, (__bridge CVEAGLContext)eagl_context, nullptr, &s->cache) != kCVReturnSuccess
        || CVPixelBufferCreate(kCFAllocatorDefault, width, height, kCVPixelFormatType_32BGRA, (__bridge CFDictionaryRef)attributes, &s->pixels) != kCVReturnSuccess
        || CVOpenGLESTextureCacheCreateTextureFromImage(kCFAllocatorDefault, s->cache, s->pixels, nullptr, GL_TEXTURE_2D, GL_RGBA, width, height,
                                                        GL_BGRA_EXT, GL_UNSIGNED_BYTE, 0, &s->texture) != kCVReturnSuccess) {
        nb_surface_destroy(s);
        return nullptr;
    }
    *gl_texture = CVOpenGLESTextureGetName(s->texture);
    return s;
}
const void *nb_surface_lock(void *surface, size_t *bytes_per_row) {
    Surface *s = static_cast<Surface *>(surface);
    if (CVPixelBufferLockBaseAddress(s->pixels, kCVPixelBufferLock_ReadOnly) != kCVReturnSuccess) return nullptr;
    *bytes_per_row = CVPixelBufferGetBytesPerRow(s->pixels);
    return CVPixelBufferGetBaseAddress(s->pixels);
}
void nb_surface_unlock(void *surface) { CVPixelBufferUnlockBaseAddress(static_cast<Surface *>(surface)->pixels, kCVPixelBufferLock_ReadOnly); }
void nb_surface_destroy(void *surface) {
    Surface *s = static_cast<Surface *>(surface);
    if (!s) return;
    if (s->texture) CFRelease(s->texture);
    if (s->pixels) CVPixelBufferRelease(s->pixels);
    if (s->cache) CFRelease(s->cache);
    delete s;
}
