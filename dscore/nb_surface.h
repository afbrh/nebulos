// A picture the GPU draws into and the CPU reads without copying it out: a CVPixelBuffer (BGRA) seen by GL as a texture.
#pragma once
#include <stddef.h>
void *nb_surface_create(void *eagl_context, int width, int height, unsigned *gl_texture);
const void *nb_surface_lock(void *surface, size_t *bytes_per_row);
void nb_surface_unlock(void *surface);
void nb_surface_destroy(void *surface);
