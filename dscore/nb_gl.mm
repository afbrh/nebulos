// melonDS's OpenGL renderer on iOS (OpenGL ES 3.0): an off-screen EAGL context, the port's ES shims (ph-src/frontend/src/gles_compat.cpp,
// written for ES 3.2) and the few things ES 3.0 lacks on top: per-target colour masks, layered attachments, border clamping.
#import <Foundation/Foundation.h>
#include <TargetConditionals.h>
#include <dlfcn.h>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <vector>
#include "frontend/glad/glad.h"
#include "nb_gl.h"
#include "nb_surface.h"

@interface EAGLContext : NSObject
+ (EAGLContext *)currentContext;
- (instancetype)initWithAPI:(NSUInteger)api;
+ (BOOL)setCurrentContext:(EAGLContext *)context;
@end

namespace {
void *gles;
void *proc(const char *name) { return dlsym(gles, name); }
template <class F> void load(F &fn, const char *name) { if (!fn) fn = reinterpret_cast<F>(proc(name)); }

PFNGLCLEARDEPTHFPROC es_clear_depthf;
PFNGLDEPTHRANGEFPROC es_depth_rangef;
PFNGLTEXIMAGE2DPROC real_tex_image_2d;
PFNGLTEXSUBIMAGE2DPROC real_tex_sub_image_2d;
PFNGLTEXIMAGE3DPROC real_tex_image_3d;
PFNGLTEXSUBIMAGE3DPROC real_tex_sub_image_3d;
PFNGLTEXSTORAGE3DPROC real_tex_storage_3d;
PFNGLREADPIXELSPROC real_read_pixels;
PFNGLTEXPARAMETERIPROC real_tex_parameteri;
PFNGLCOLORMASKPROC real_color_mask;
PFNGLDRAWBUFFERSPROC real_draw_buffers;
PFNGLDRAWELEMENTSPROC real_draw_elements;
PFNGLDRAWARRAYSPROC real_draw_arrays;

// ---- the DS colour format (1_5_5_5_REV), which ES lacks: as the port's gles_compat.cpp does it
std::vector<uint16_t> to_5551(const void *data, size_t count) {
    const auto *in = static_cast<const uint16_t *>(data);
    std::vector<uint16_t> out(count);
    for (size_t i = 0; i < count; i++) { const uint16_t v = in[i]; out[i] = uint16_t((v & 0x1F) << 11 | ((v >> 5) & 0x1F) << 6 | ((v >> 10) & 0x1F) << 1 | (v >> 15)); }
    return out;
}
std::set<GLuint> array_textures;
void note_array() { GLint t = 0; glad_glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY, &t); if (t) array_textures.insert(GLuint(t)); }
void APIENTRY tex_image_2d(GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h, GLint border, GLenum format, GLenum type, const void *data) {
    if (type != GL_UNSIGNED_SHORT_1_5_5_5_REV) return real_tex_image_2d(target, level, internal, w, h, border, format, type, data);
    if (!data) return real_tex_image_2d(target, level, internal, w, h, border, format, GL_UNSIGNED_SHORT_5_5_5_1, nullptr);
    const auto px = to_5551(data, size_t(w) * h);
    real_tex_image_2d(target, level, internal, w, h, border, format, GL_UNSIGNED_SHORT_5_5_5_1, px.data());
}
void APIENTRY tex_sub_image_2d(GLenum target, GLint level, GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, const void *data) {
    if (type != GL_UNSIGNED_SHORT_1_5_5_5_REV || !data) return real_tex_sub_image_2d(target, level, x, y, w, h, format, type, data);
    const auto px = to_5551(data, size_t(w) * h);
    real_tex_sub_image_2d(target, level, x, y, w, h, format, GL_UNSIGNED_SHORT_5_5_5_1, px.data());
}
void APIENTRY tex_image_3d(GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h, GLsizei d, GLint border, GLenum format, GLenum type, const void *data) {
    if (target == GL_TEXTURE_2D_ARRAY) note_array();
    if (type != GL_UNSIGNED_SHORT_1_5_5_5_REV) return real_tex_image_3d(target, level, internal, w, h, d, border, format, type, data);
    if (!data) return real_tex_image_3d(target, level, internal, w, h, d, border, format, GL_UNSIGNED_SHORT_5_5_5_1, nullptr);
    const auto px = to_5551(data, size_t(w) * h * d);
    real_tex_image_3d(target, level, internal, w, h, d, border, format, GL_UNSIGNED_SHORT_5_5_5_1, px.data());
}
void APIENTRY tex_sub_image_3d(GLenum target, GLint level, GLint x, GLint y, GLint z, GLsizei w, GLsizei h, GLsizei d, GLenum format, GLenum type, const void *data) {
    if (type != GL_UNSIGNED_SHORT_1_5_5_5_REV || !data) return real_tex_sub_image_3d(target, level, x, y, z, w, h, d, format, type, data);
    const auto px = to_5551(data, size_t(w) * h * d);
    real_tex_sub_image_3d(target, level, x, y, z, w, h, d, format, GL_UNSIGNED_SHORT_5_5_5_1, px.data());
}
void APIENTRY tex_storage_3d(GLenum target, GLsizei levels, GLenum internal, GLsizei w, GLsizei h, GLsizei d) {
    if (target == GL_TEXTURE_2D_ARRAY) note_array();
    real_tex_storage_3d(target, levels, internal, w, h, d);
}
void APIENTRY read_pixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, void *data) {
    if (type != GL_UNSIGNED_SHORT_1_5_5_5_REV || format != GL_RGBA) return real_read_pixels(x, y, w, h, format, type, data);
    std::vector<uint8_t> rgba(size_t(w) * h * 4);
    real_read_pixels(x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    auto *out = static_cast<uint16_t *>(data);
    for (size_t i = 0; i < size_t(w) * h; i++) { const uint8_t *p = &rgba[i * 4]; out[i] = uint16_t((p[0] >> 3) | (p[1] >> 3) << 5 | (p[2] >> 3) << 10 | (p[3] >= 128 ? 0x8000 : 0)); }
}
void APIENTRY draw_buffer(GLenum buf) { real_draw_buffers(1, &buf); }
void APIENTRY clear_depth(GLdouble d) { es_clear_depthf(GLfloat(d)); }
void APIENTRY depth_range(GLdouble n, GLdouble f) { es_depth_rangef(GLfloat(n), GLfloat(f)); }
void *APIENTRY map_buffer(GLenum target, GLenum access) {
    GLint size = 0;
    glad_glGetBufferParameteriv(target, GL_BUFFER_SIZE, &size);
    const GLbitfield bits = access == GL_READ_ONLY ? GL_MAP_READ_BIT : access == GL_WRITE_ONLY ? GL_MAP_WRITE_BIT : GL_MAP_READ_BIT | GL_MAP_WRITE_BIT;
    return glad_glMapBufferRange(target, 0, size, bits);
}
void APIENTRY bind_frag_data_location(GLuint, GLuint, const GLchar *) {}
void APIENTRY debug_message_callback(GLDEBUGPROC, const void *) {}

// ---- ES 3.0 only ----
// Attaching a whole array texture (ES 3.2's layered attachment; nothing here picks a layer in a shader, so layer 0 is what is drawn).
void APIENTRY framebuffer_texture(GLenum target, GLenum attachment, GLuint tex, GLint level) {
    if (array_textures.count(tex)) glad_glFramebufferTextureLayer(target, attachment, tex, level, 0);
    else glad_glFramebufferTexture2D(target, attachment, GL_TEXTURE_2D, tex, level);
}
void APIENTRY tex_parameteri(GLenum target, GLenum name, GLint value) {
    if (value == GL_CLAMP_TO_BORDER) value = GL_CLAMP_TO_EDGE;   // (ES 3.0 has no border colour)
    real_tex_parameteri(target, name, value);
}
// Per-target colour masks. ES 3.0 has one mask for all targets: the wanted masks are kept and applied at each draw.
struct Mask { GLboolean c[4]; bool none() const { return !c[0] && !c[1] && !c[2] && !c[3]; } bool operator==(const Mask &o) const { return !memcmp(c, o.c, 4); } };
Mask masks[2] = {{{1, 1, 1, 1}}, {{1, 1, 1, 1}}};
void APIENTRY color_mask_i(GLuint i, GLboolean r, GLboolean g, GLboolean b, GLboolean a) { if (i < 2) masks[i] = {{r, g, b, a}}; }
void APIENTRY color_mask(GLboolean r, GLboolean g, GLboolean b, GLboolean a) { masks[0] = masks[1] = {{r, g, b, a}}; real_color_mask(r, g, b, a); }
void set_mask(const Mask &m) { real_color_mask(m.c[0], m.c[1], m.c[2], m.c[3]); }
template <class Draw> void draw_masked(Draw draw) {
    GLint second = GL_NONE;
    glad_glGetIntegerv(GL_DRAW_BUFFER1, &second);
    if (second == GL_NONE || masks[0] == masks[1]) { set_mask(masks[0]); draw(); return; }
    const GLenum both[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1}, first_only[2] = {GL_COLOR_ATTACHMENT0, GL_NONE}, second_only[2] = {GL_NONE, GL_COLOR_ATTACHMENT1};
    if (masks[1].none()) { real_draw_buffers(2, first_only); set_mask(masks[0]); draw(); }
    else if (masks[0].none()) { real_draw_buffers(2, second_only); set_mask(masks[1]); draw(); }
    else {
        GLboolean depth_write = 1;
        glad_glGetBooleanv(GL_DEPTH_WRITEMASK, &depth_write);
        // (a draw that writes depth is an opaque one: the attribute target's left-out channels are not read then, so one pass with the colour's mask)
        if (depth_write && glad_glIsEnabled(GL_DEPTH_TEST)) { set_mask(masks[0]); draw(); return; }
        GLint front = 0xFF, back = 0xFF;
        glad_glGetIntegerv(GL_STENCIL_WRITEMASK, &front); glad_glGetIntegerv(GL_STENCIL_BACK_WRITEMASK, &back);
        real_draw_buffers(2, first_only); set_mask(masks[0]); glad_glStencilMask(0); draw();
        glad_glStencilMaskSeparate(GL_FRONT, front); glad_glStencilMaskSeparate(GL_BACK, back);
        real_draw_buffers(2, second_only); set_mask(masks[1]); draw();
    }
    real_draw_buffers(2, both);
}
void APIENTRY draw_elements(GLenum mode, GLsizei count, GLenum type, const void *indices) { draw_masked([&] { real_draw_elements(mode, count, type, indices); }); }
void APIENTRY draw_arrays(GLenum mode, GLint first, GLsizei count) { draw_masked([&] { real_draw_arrays(mode, first, count); }); }

// Uniform buffer binding points: melonDS numbers them past ES 3.0's 24, so they are renumbered. Its scanline block (22) is split in two
// (third_party/gles_shaders.cmake): the second half sits on a point of its own.
PFNGLUNIFORMBLOCKBINDINGPROC real_uniform_block_binding;
PFNGLBINDBUFFERBASEPROC real_bind_buffer_base;
constexpr GLuint SCANLINES = 22, SCANLINES_HI = 1000;
constexpr GLsizeiptr HALF = 96 * 160;
std::map<GLuint, GLuint> slots;
GLuint slot(GLuint binding) { auto it = slots.find(binding); if (it != slots.end()) return it->second; const GLuint n = GLuint(slots.size()); slots[binding] = n; return n; }
void APIENTRY uniform_block_binding(GLuint program, GLuint index, GLuint binding) {
    real_uniform_block_binding(program, index, slot(binding));
    if (binding != SCANLINES) return;
    const GLuint hi = glad_glGetUniformBlockIndex(program, "ubScanlineConfigHi");
    if (hi != GL_INVALID_INDEX) real_uniform_block_binding(program, hi, slot(SCANLINES_HI));
}
void APIENTRY bind_buffer_base(GLenum target, GLuint binding, GLuint buffer) {
    if (target != GL_UNIFORM_BUFFER) return real_bind_buffer_base(target, binding, buffer);
    if (binding != SCANLINES) return real_bind_buffer_base(target, slot(binding), buffer);
    glad_glBindBufferRange(target, slot(SCANLINES_HI), buffer, HALF, HALF);
    glad_glBindBufferRange(target, slot(SCANLINES), buffer, 0, HALF);
}

GLuint read_fbo, surface_fbo[2], drawn, copy_program, copy_vao;
void *surface[2];
GLsync fence[2];
}  // namespace

void *nb_gl_create(void) {
    if (!gles) gles = dlopen("/System/Library/Frameworks/OpenGLES.framework/OpenGLES", RTLD_NOW);
    Class c = NSClassFromString(@"EAGLContext");
    if (!gles || !c) return nullptr;
    EAGLContext *ctx = [[c alloc] initWithAPI:3];
    return ctx ? (void *)CFBridgingRetain(ctx) : nullptr;
}

bool nb_gl_make_current(void *context) {
    Class c = NSClassFromString(@"EAGLContext");
    if (![c setCurrentContext:(__bridge EAGLContext *)context]) return false;
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(proc))) return false;
    // what glad loads only for desktop GL 3.1 and later
    load(glad_glGetUniformBlockIndex, "glGetUniformBlockIndex");
    load(glad_glUniformBlockBinding, "glUniformBlockBinding");
    load(glad_glBindBufferBase, "glBindBufferBase");
    load(glad_glBindBufferRange, "glBindBufferRange");
    load(glad_glDrawArraysInstanced, "glDrawArraysInstanced");
    load(glad_glTexStorage2D, "glTexStorage2D");
    load(glad_glTexStorage3D, "glTexStorage3D");
    load(glad_glGenSamplers, "glGenSamplers");
    load(glad_glBindSampler, "glBindSampler");
    load(glad_glSamplerParameteri, "glSamplerParameteri");
    load(glad_glDeleteSamplers, "glDeleteSamplers");
    load(glad_glProgramParameteri, "glProgramParameteri");
    load(glad_glProgramBinary, "glProgramBinary");
    load(glad_glGetProgramBinary, "glGetProgramBinary");
    load(es_clear_depthf, "glClearDepthf");
    load(es_depth_rangef, "glDepthRangef");
    glad_glDebugMessageCallback = debug_message_callback;
    slots.clear();
    real_uniform_block_binding = glad_glUniformBlockBinding; glad_glUniformBlockBinding = uniform_block_binding;
    real_bind_buffer_base = glad_glBindBufferBase; glad_glBindBufferBase = bind_buffer_base;
    if (!glad_glGenSamplers || !glad_glTexStorage3D || !glad_glDrawBuffers || !glad_glUniformBlockBinding || !es_clear_depthf) return false;
    array_textures.clear();
    real_tex_image_2d = glad_glTexImage2D; glad_glTexImage2D = tex_image_2d;
    real_tex_sub_image_2d = glad_glTexSubImage2D; glad_glTexSubImage2D = tex_sub_image_2d;
    real_tex_image_3d = glad_glTexImage3D; glad_glTexImage3D = tex_image_3d;
    real_tex_sub_image_3d = glad_glTexSubImage3D; glad_glTexSubImage3D = tex_sub_image_3d;
    real_tex_storage_3d = glad_glTexStorage3D; glad_glTexStorage3D = tex_storage_3d;
    real_read_pixels = glad_glReadPixels; glad_glReadPixels = read_pixels;
    real_tex_parameteri = glad_glTexParameteri; glad_glTexParameteri = tex_parameteri;
    real_draw_buffers = glad_glDrawBuffers;
    real_color_mask = glad_glColorMask; glad_glColorMask = color_mask; glad_glColorMaski = color_mask_i;
    real_draw_elements = glad_glDrawElements; glad_glDrawElements = draw_elements;
    real_draw_arrays = glad_glDrawArrays; glad_glDrawArrays = draw_arrays;
    glad_glFramebufferTexture = framebuffer_texture;
    glad_glDrawBuffer = draw_buffer;
    glad_glClearDepth = clear_depth;
    glad_glDepthRange = depth_range;
    glad_glMapBuffer = map_buffer;
    glad_glBindFragDataLocation = bind_frag_data_location;
    glad_glGenFramebuffers(1, &read_fbo);
    surface[0] = surface[1] = nullptr;
    copy_program = 0;
    fence[0] = fence[1] = nullptr;
    load(glad_glFenceSync, "glFenceSync");
    load(glad_glClientWaitSync, "glClientWaitSync");
    load(glad_glDeleteSync, "glDeleteSync");
    load(glad_glGenVertexArrays, "glGenVertexArrays");
    load(glad_glBindVertexArray, "glBindVertexArray");
    std::fprintf(stderr, "[nbds] %s, %s\n", glad_glGetString(GL_VERSION), glad_glGetString(GL_RENDERER));
    return true;
}

// Draws layer [layer] of the array texture [texture] into the bound framebuffer at row [y]. (A blit from a layer took layer 0 both
// times on the iPhone: both screens showed the same view.)

GLint copy_layer, copy_y;
void make_copier() {
    const char *vs = "#version 300 es\nvoid main() { gl_Position = vec4(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0, 0.0, 1.0); }\n";
    const char *fs = "#version 300 es\nprecision highp float;\nprecision highp sampler2DArray;\nuniform sampler2DArray picture;\nuniform int layer;\nuniform int y0;\nout vec4 colour;\n"
                     "void main() { colour = texelFetch(picture, ivec3(int(gl_FragCoord.x), int(gl_FragCoord.y) - y0, layer), 0); }\n";
    copy_program = glad_glCreateProgram();
    for (int i = 0; i < 2; i++) {
        const GLuint shader = glad_glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
        glad_glShaderSource(shader, 1, i ? &fs : &vs, nullptr);
        glad_glCompileShader(shader);
        glad_glAttachShader(copy_program, shader);
        glad_glDeleteShader(shader);
    }
    glad_glLinkProgram(copy_program);
    GLint ok = 0;
    glad_glGetProgramiv(copy_program, GL_LINK_STATUS, &ok);
    if (!ok) std::fprintf(stderr, "[nbds] the picture copier did not link\n");
    copy_layer = glad_glGetUniformLocation(copy_program, "layer");
    copy_y = glad_glGetUniformLocation(copy_program, "y0");
    glad_glGenVertexArrays(1, &copy_vao);
}

// Both screens of the finished frame (layers 0 and 1), blue first, one under the other. glReadPixels takes some 33 ms for a 5x
// picture on the iPhone, so the GPU draws both into memory the CPU can see (nb_surface.h) and that is read instead: this frame goes
// into one surface and the one before, finished by now, is handed out from the other. One frame behind, and no waiting.
void nb_gl_read(unsigned texture, int width, int height, uint32_t *out) {
    GLint was_read = 0, was_draw = 0;
    glad_glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &was_read);
    glad_glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &was_draw);
    const GLboolean scissor = glad_glIsEnabled(GL_SCISSOR_TEST);
    if (!surface[0]) {
        for (int i = 0; i < 2; i++) {
            GLint bound = 0;
            glad_glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
            unsigned name = 0;
            surface[i] = nb_surface_create((__bridge void *)[NSClassFromString(@"EAGLContext") currentContext], width, height * 2, &name);
            if (!surface[i]) { std::fprintf(stderr, "[nbds] no shared picture memory\n"); return; }
            glad_glBindTexture(GL_TEXTURE_2D, name);
            real_tex_parameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            real_tex_parameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glad_glBindTexture(GL_TEXTURE_2D, GLuint(bound));
            glad_glGenFramebuffers(1, &surface_fbo[i]);
            glad_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, surface_fbo[i]);
            glad_glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, name, 0);
        }
        drawn = 0;
    }
    const int now = drawn & 1;
#if TARGET_OS_SIMULATOR
    // (the simulator does not show the GPU's drawing in shared memory; it can read blue first, and its speed does not matter)
    glad_glBindFramebuffer(GL_READ_FRAMEBUFFER, read_fbo);
    for (int i = 0; i < 2; i++) {
        glad_glFramebufferTextureLayer(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, texture, 0, i);
        glad_glReadBuffer(GL_COLOR_ATTACHMENT0);
        real_read_pixels(0, 0, width, height, 0x80E1 /* GL_BGRA */, GL_UNSIGNED_BYTE, out + size_t(width) * height * i);
    }
    glad_glBindFramebuffer(GL_READ_FRAMEBUFFER, GLuint(was_read));
    return;
#endif
    GLint program = 0, vao = 0, unit = 0, bound = 0, view[4];
    glad_glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    glad_glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glad_glGetIntegerv(GL_ACTIVE_TEXTURE, &unit);
    glad_glGetIntegerv(GL_VIEWPORT, view);
    const GLboolean blend = glad_glIsEnabled(GL_BLEND), depth = glad_glIsEnabled(GL_DEPTH_TEST), stencil = glad_glIsEnabled(GL_STENCIL_TEST), cull = glad_glIsEnabled(GL_CULL_FACE);
    if (!copy_program) make_copier();
    glad_glActiveTexture(GL_TEXTURE0);
    glad_glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY, &bound);
    glad_glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
    glad_glDisable(GL_SCISSOR_TEST); glad_glDisable(GL_BLEND); glad_glDisable(GL_DEPTH_TEST); glad_glDisable(GL_STENCIL_TEST); glad_glDisable(GL_CULL_FACE);
    real_color_mask(1, 1, 1, 1);
    glad_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, surface_fbo[now]);
    glad_glUseProgram(copy_program);
    glad_glBindVertexArray(copy_vao);
    for (int i = 0; i < 2; i++) {
        glad_glViewport(0, height * i, width, height);
        glad_glUniform1i(copy_layer, i);
        glad_glUniform1i(copy_y, height * i);
        real_draw_arrays(GL_TRIANGLES, 0, 3);
    }
    set_mask(masks[0]);
    glad_glBindTexture(GL_TEXTURE_2D_ARRAY, GLuint(bound));
    glad_glActiveTexture(GLenum(unit));
    glad_glUseProgram(GLuint(program));
    glad_glBindVertexArray(GLuint(vao));
    glad_glViewport(view[0], view[1], view[2], view[3]);
    if (blend) glad_glEnable(GL_BLEND);
    if (depth) glad_glEnable(GL_DEPTH_TEST);
    if (stencil) glad_glEnable(GL_STENCIL_TEST);
    if (cull) glad_glEnable(GL_CULL_FACE);
    if (fence[now]) glad_glDeleteSync(fence[now]);
    fence[now] = glad_glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    glad_glFlush();
    glad_glBindFramebuffer(GL_READ_FRAMEBUFFER, GLuint(was_read));
    glad_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, GLuint(was_draw));
    if (scissor) glad_glEnable(GL_SCISSOR_TEST);
    if (++drawn < 2) return;
    const int before = now ^ 1;
    if (fence[before]) glad_glClientWaitSync(fence[before], GL_SYNC_FLUSH_COMMANDS_BIT, 100000000);
    size_t row = 0;
    const auto *from = static_cast<const uint8_t *>(nb_surface_lock(surface[before], &row));
    if (!from) return;
    const size_t line = size_t(width) * 4;
    if (row == line) memcpy(out, from, line * height * 2);
    else for (int y = 0; y < height * 2; y++) memcpy(out + size_t(width) * y, from + row * y, line);
    nb_surface_unlock(surface[before]);
}

void nb_gl_destroy(void *context) {
    for (void *&one : surface) { nb_surface_destroy(one); one = nullptr; }
    [NSClassFromString(@"EAGLContext") setCurrentContext:nil];
    if (context) CFRelease(context);
}
