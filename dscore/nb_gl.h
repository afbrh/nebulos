#pragma once
#include <stdint.h>
// The OpenGL ES context the DS renderer draws with on iOS (nb_gl.mm).
void *nb_gl_create(void);
bool nb_gl_make_current(void *context);
void nb_gl_read(unsigned texture, int width, int height, uint32_t *out);
void nb_gl_destroy(void *context);
