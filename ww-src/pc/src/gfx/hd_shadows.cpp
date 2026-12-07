// Dynamic shadows (see pc/include/pc/hd_effects.h).
//
// Port of Dusklight's shadow_mod (the Twilight Princess PC port), called straight on Aurora instead
// of through its mod services. At the start of the 3D scene the opaque draw lists the actors filled
// this frame (BG, actors, player) are replayed into an offscreen pass with a light-space projection:
// the depth of that pass is the shadow map. After the opaque lists, the scene depth is resolved and a
// fullscreen draw unprojects every pixel, PCF-compares it against the map and multiplies the result
// over the EFB, before the translucent lists, particles and the 2D.
//
// The light is the sun or the moon (from the time of day, as dScnKy_env_light_c::setSunpos places
// them); stages that are not outdoors use the room's base light when it has one, else no shadows.
//
// The optional contact-shadow raymarch is reimplemented from Panos Karabelas' screen-space shadows
// (MIT, via Spartan Engine); see pc/src/gfx/licenses/SPARTAN-MIT.txt.
#include "pc/hd_effects.h"

#include "JSystem/J3DGraphBase/J3DShape.h"
#include "JSystem/J3DGraphBase/J3DSys.h"
#include "d/d_com_inf_game.h"
#include "d/d_kankyo.h"
#include "d/d_stage.h"
#include "d/actor/d_a_sea.h"
#include "f_op/f_op_view.h"

#include <aurora/gfx.hpp>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/gx/GXGet.h>
#include <webgpu/webgpu.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <initializer_list>
#include <type_traits>

namespace gfx = aurora::gfx;

namespace {

// --- Shader ---

// Depth conventions (both reversed Z): the scene snapshot has 1.0 at the camera near plane; the
// shadow map, rendered through the game's GX pipeline with a GC-convention light matrix, stores
// clip.z, i.e. 1.0 nearest to the light and 0.0 at the light frustum far plane.
const char* const kCompositeShader = R"(
struct Uniforms {
    world_from_view: mat4x4f, // camera view -> world
    view_from_proj: mat4x4f,  // scene depth -> view space (contact shadows)
    proj_from_view: mat4x4f,  // view -> clip (contact shadows re-projection)
    light_vp: mat4x4f,        // world -> light receiver projection (UV/depth basis)
    light_dir_view: vec3f,    // direction *toward* the light, view space, normalized
    bias: f32,                // shadow-map depth bias (reversed-depth units)
    size: vec2f,              // shadow map size in texels
    inv_size: vec2f,
    edge_fade_width: f32,
    strength: f32,            // final darkening amount, horizon fade baked in
    pcf_taps: f32,            // maximum filter radius in map texels
    contact_enabled: f32,
    contact_thickness: f32,   // view-space thickness threshold
    contact_length: f32,      // view-space march distance
    debug_mode: u32,          // 0 = composite, 1 = shadow map, 3 = occlusion, 4 = normals, 5 = facing/bounds/depth
    normal_offset: f32,       // receiver offset along its normal, world units per unit of (1 - N.L)
    tint: vec4f,
    depth_range: f32,         // light far - near, world units
    texel_world: f32,         // map texel size, world units
    _pad1: vec2f,
    water: vec4f,             // x: 1 on stages with the sea, y: sea level (world)              // shadow color multiplier at full occlusion (before strength)
}

@group(0) @binding(0) var scene_depth: texture_2d<f32>;
@group(0) @binding(1) var shadow_map: texture_2d<f32>;
@group(0) @binding(2) var<uniform> uniforms: Uniforms;
@group(0) @binding(3) var bg_depth: texture_2d<f32>; // depth after the terrain lists only

struct VertexOutput {
    @builtin(position) position: vec4f,
    @location(0) uv: vec2f,
}

@vertex
fn vs_main(@builtin(vertex_index) index: u32) -> VertexOutput {
    var out: VertexOutput;
    let uv = vec2f(f32((index << 1u) & 2u), f32(index & 2u));
    out.position = vec4f(uv * vec2f(2.0, -2.0) + vec2f(-1.0, 1.0), 0.0, 1.0);
    out.uv = uv;
    return out;
}

fn load_shadow(texel: vec2<i32>) -> f32 {
    let clamped = clamp(texel, vec2<i32>(0i), vec2<i32>(uniforms.size) - 1i);
    return textureLoad(shadow_map, clamped, 0i).r;
}

// 1.0 when the receiver at light-space depth `receiver` is behind the map texel.
fn shadow_test(texel: vec2<i32>, receiver: f32) -> f32 {
    // Reversed depth: a larger stored value is closer to the light, i.e. an occluder.
    return select(0.0, 1.0, load_shadow(texel) > receiver + uniforms.bias);
}

fn shadow_compare_bilinear(coordinates: vec2f, receiver: f32) -> f32 {
    let base = floor(coordinates);
    let f = coordinates - base;
    let texel = vec2<i32>(base);
    let s00 = shadow_test(texel, receiver);
    let s10 = shadow_test(texel + vec2<i32>(1i, 0i), receiver);
    let s01 = shadow_test(texel + vec2<i32>(0i, 1i), receiver);
    let s11 = shadow_test(texel + vec2<i32>(1i, 1i), receiver);
    return mix(mix(s00, s10, f.x), mix(s01, s11, f.x), f.y);
}

const POISSON = array<vec2f, 16>(
    vec2f(-0.94201624, -0.39906216), vec2f(0.94558609, -0.76890725), vec2f(-0.09418410, -0.92938870),
    vec2f(0.34495938, 0.29387760), vec2f(-0.91588581, 0.45771432), vec2f(-0.81544232, -0.87912464),
    vec2f(-0.38277543, 0.27676845), vec2f(0.97484398, 0.75648379), vec2f(0.44323325, -0.97511554),
    vec2f(0.53742981, -0.47373420), vec2f(-0.26496911, -0.41893023), vec2f(0.79197514, 0.19090188),
    vec2f(-0.24188840, 0.99706507), vec2f(-0.81409955, 0.91437590), vec2f(0.19984126, 0.78641367),
    vec2f(0.14383161, -0.14100790));

// Contact-hardening PCF (PCSS-like): a 3x3 blocker search gives the occluder distance, which sets
// the filter radius (sharper near the contact, softer further away); fully lit pixels stop there.
fn sample_shadow_pcf(light_uv: vec2f, receiver: f32) -> f32 {
    let coordinates = light_uv * uniforms.size - 0.5;
    let center = vec2<i32>(floor(coordinates + 0.5));
    var blockers = 0.0;
    var blocker_depth = 0.0;
    for (var y = -1i; y <= 1i; y += 1i) {
        for (var x = -1i; x <= 1i; x += 1i) {
            let d = load_shadow(center + vec2<i32>(x, y) * 3i);
            if d > receiver + uniforms.bias {
                blockers += 1.0;
                blocker_depth += d;
            }
        }
    }
    if blockers == 0.0 {
        return 0.0;
    }
    // Reversed depth units -> world units along the light.
    let distance = (blocker_depth / blockers - receiver) * uniforms.depth_range;
    let radius = clamp((1.5 + distance * 0.05) / uniforms.texel_world, 0.75, uniforms.pcf_taps);
    var sum = 0.0;
    for (var i = 0; i < 16; i += 1) {
        sum += shadow_compare_bilinear(coordinates + POISSON[i] * radius, receiver);
    }
    return sum / 16.0;
}

// Fades shadows out near the map edge so receivers leaving the light's coverage don't pop.
fn shadow_edge_fade(light_uv: vec2f) -> f32 {
    let edge_uv = uniforms.edge_fade_width * max(uniforms.inv_size.x, uniforms.inv_size.y);
    let distance_to_edge = min(min(light_uv.x, 1.0 - light_uv.x), min(light_uv.y, 1.0 - light_uv.y));
    return select(1.0, saturate(distance_to_edge / edge_uv), edge_uv > 0.0);
}

fn scene_depth_at(uv: vec2f) -> f32 {
    let size = vec2<i32>(textureDimensions(scene_depth));
    let texel = clamp(vec2<i32>(uv * vec2f(size)), vec2<i32>(0i), size - 1i);
    return textureLoad(scene_depth, texel, 0i).r;
}

fn view_position(uv: vec2f, depth: f32) -> vec3f {
    let ndc = vec4f(uv.x * 2.0 - 1.0, 1.0 - 2.0 * uv.y, depth, 1.0);
    let position = uniforms.view_from_proj * ndc;
    return position.xyz / position.w;
}

fn view_position_at(pixel: vec2f) -> vec3f {
    let size = vec2f(textureDimensions(scene_depth));
    let uv = pixel / size;
    return view_position(uv, scene_depth_at(uv));
}

// Face normal (view space) from the neighbor on each axis closest in depth (clean silhouettes).
fn reconstruct_normal(pixel: vec2f, center: vec3f) -> vec3f {
    let l = view_position_at(pixel + vec2f(-1.0, 0.0));
    let r = view_position_at(pixel + vec2f(1.0, 0.0));
    let t = view_position_at(pixel + vec2f(0.0, -1.0));
    let b = view_position_at(pixel + vec2f(0.0, 1.0));
    let dx = select(r - center, center - l, abs(l.z - center.z) < abs(r.z - center.z));
    let dy = select(b - center, center - t, abs(t.z - center.z) < abs(b.z - center.z));
    let n = cross(dy, dx);
    let len = length(n);
    if !(len > 1e-20) {
        return normalize(-center);
    }
    let unit = n / len;
    return select(-unit, unit, dot(unit, -center) >= 0.0);
}

// 1 on actors (characters, objects): drawn in front of the terrain-only depth.
fn actor_weight(pixel: vec2f, depth: f32, z: f32) -> f32 {
    let size = vec2<i32>(textureDimensions(bg_depth));
    let b = textureLoad(bg_depth, clamp(vec2<i32>(pixel), vec2<i32>(0i), size - 1i), 0i).r;
    if depth <= b {
        return 0.0;
    }
    if b <= 0.0 {
        return 1.0;
    }
    return smoothstep(4.0, 16.0, z - view_position(vec2f(0.5), b).z);
}

// 1 on the sea surface (flat, at sea level, on stages with the sea): water receives no shadow.
fn water_weight(world: vec3f, normal_view: vec3f) -> f32 {
    if uniforms.water.x == 0.0 {
        return 0.0;
    }
    let up = (uniforms.world_from_view * vec4f(normal_view, 0.0)).y;
    return smoothstep(0.7, 0.85, up) * (1.0 - smoothstep(25.0, 40.0, abs(world.y - uniforms.water.y)));
}

// Interleaved gradient noise (Jimenez); fixed per-pixel dither.
fn ign(pixel: vec2f) -> f32 {
    return fract(52.9829189 * fract(dot(pixel, vec2f(0.06711056, 0.00583715))));
}

// Contact shadows are a near-field effect: position reconstruction error grows with distance while
// the thickness threshold is fixed.
fn contact_shadow_fade(view_distance: f32) -> f32 {
    return saturate(1.0 - (view_distance - 3000.0) / 5000.0);
}

// Screen-space shadows (Panos Karabelas): march toward the light in view space; occluded when the
// ray passes behind the depth buffer by less than the thickness threshold.
fn contact_shadow(origin: vec3f, pixel: vec2f) -> f32 {
    let steps = 16;
    let step_vec = uniforms.light_dir_view * (uniforms.contact_length / f32(steps));
    var ray = origin + step_vec * ign(pixel);
    for (var i = 0; i < steps; i += 1) {
        ray += step_vec;
        let clip = uniforms.proj_from_view * vec4f(ray, 1.0);
        if clip.w <= 0.0 {
            break;
        }
        let ray_ndc = clip.xyz / clip.w;
        let ray_uv = vec2f(0.5 + 0.5 * ray_ndc.x, 0.5 - 0.5 * ray_ndc.y);
        if any(ray_uv < vec2f(0.0)) || any(ray_uv > vec2f(1.0)) {
            break;
        }
        let scene = scene_depth_at(ray_uv);
        if scene <= 0.0 {
            continue;
        }
        // Positive delta = the ray is behind the scene surface (view space looks down -z).
        let delta = view_position(ray_uv, scene).z - ray.z;
        if delta > 0.0 && delta < uniforms.contact_thickness {
            return 1.0;
        }
    }
    return 0.0;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    if uniforms.debug_mode == 1u {
        let value = load_shadow(vec2<i32>(in.uv * uniforms.size));
        return vec4f(value, value, value, 1.0);
    }
    let depth = scene_depth_at(in.uv);
    if depth <= 0.0 {
        // Sky / cleared pixels receive no shadow.
        return select(vec4f(1.0), vec4f(0.0, 0.0, 0.0, 1.0), uniforms.debug_mode >= 3u);
    }

    // Normal offset and slope fade: no acne on surfaces grazing the light, and nothing added on the
    // sides facing away from it (the game's own lighting already shades them).
    // Characters: a larger offset (no self-shadowing of faces by hair or hats), wider slope fade and
    // lighter shadows, so the toon shading stays readable.
    let origin = view_position(in.uv, depth);
    let actor = actor_weight(in.position.xy, depth, origin.z);
    let normal = reconstruct_normal(in.position.xy, origin);
    let n_dot_l = dot(normal, uniforms.light_dir_view);
    let facing = smoothstep(0.0, mix(0.25, 0.6, actor), n_dot_l);
    let offset = normal * uniforms.normal_offset * (mix(0.5, 4.0, actor) + 1.5 * (1.0 - saturate(n_dot_l)));
    let world = (uniforms.world_from_view * vec4f(origin + offset, 1.0)).xyz;
    let dry = 1.0 - water_weight((uniforms.world_from_view * vec4f(origin, 1.0)).xyz, normal);

    let light_clip = uniforms.light_vp * vec4f(world, 1.0);
    let light_ndc = light_clip.xyz / light_clip.w;
    let receiver = light_ndc.z;
    let light_uv = vec2f(0.5 + 0.5 * light_ndc.x, 0.5 - 0.5 * light_ndc.y);
    let in_shadow_bounds = all(light_uv >= vec2f(0.0)) && all(light_uv <= vec2f(1.0)) &&
        receiver > 0.0 && receiver <= 1.0;

    if uniforms.debug_mode == 2u {
        return vec4f(actor, actor, actor, 1.0);
    }
    if uniforms.debug_mode == 6u {
        return vec4f(1.0 - dry, actor, 0.0, 1.0);
    }
    if uniforms.debug_mode == 4u {
        return vec4f(normal * 0.5 + 0.5, 1.0);
    }
    if uniforms.debug_mode == 5u {
        return vec4f(facing, select(0.0, 1.0, in_shadow_bounds), saturate(receiver), 1.0);
    }
    var occlusion = 0.0;
    if in_shadow_bounds {
        occlusion = sample_shadow_pcf(light_uv, receiver) * shadow_edge_fade(light_uv) * facing * dry;
    }
    if uniforms.debug_mode == 3u {
        return vec4f(occlusion, occlusion, occlusion, 1.0);
    }

    if uniforms.contact_enabled != 0.0 && occlusion < 1.0 {
        let fade = contact_shadow_fade(-origin.z) * facing * (1.0 - actor) * dry;
        if fade > 0.0 {
            occlusion = max(occlusion, 0.5 * fade * contact_shadow(origin + normal * 2.0, in.position.xy));
        }
    }

    // Characters and objects: no shadow on themselves. Their normals are rebuilt from the depth
    // buffer, one per polygon, so even a light shadow showed the facets (squares on Link's face);
    // the game's toon lighting shades them.
    let amount = uniforms.strength * occlusion * (1.0 - actor);
    let value = mix(vec3f(1.0), uniforms.tint.rgb, amount);
    return vec4f(value, 1.0);
}
)";

// --- State ---

constexpr float kLightDistance = 30000.0f;
constexpr float kLightNear = 100.0f;
constexpr float kLightFar = 60000.0f;
constexpr float kMaxLightLookahead = 10000.0f;
constexpr float kBoxRadius = 6000.0f;  // world units around the camera covered by the map
constexpr float kBias = 12.0f;         // world units along the light direction
constexpr float kEdgeFadeWidth = 128.0f;

// Mirror of the WGSL Uniforms struct.
struct ShadowUniforms {
    float world_from_view[16];
    float view_from_proj[16];
    float proj_from_view[16];
    float light_vp[16];
    float light_dir_view[3];
    float bias;
    float size[2];
    float inv_size[2];
    float edge_fade_width;
    float strength;
    float pcf_taps;
    float contact_enabled;
    float contact_thickness;
    float contact_length;
    uint32_t debug_mode;
    float normal_offset;
    float tint[4];
    float depth_range;
    float texel_world;
    float _pad1[2];
    float water[4];
};
static_assert(sizeof(ShadowUniforms) == 368);

struct CompositePayload {
    WGPUTextureView sceneDepth;  // frame-pooled
    WGPUTextureView shadowMap;   // frame-pooled
    WGPUTextureView bgDepth;     // frame-pooled (the scene depth when unavailable)
    uint32_t uniformOffset;
    uint32_t uniformSize;
    uint32_t debug;
};
static_assert(sizeof(CompositePayload) <= gfx::InlineDrawPayloadSize);
static_assert(std::is_trivially_copyable_v<CompositePayload>);

using Mat4 = float[4][4];

struct MapPass {
    bool ready = false;
    WGPUTextureView shadowMap = nullptr;  // frame-pooled, valid for this frame only
    uint32_t mapSize = 0;
    float lightVp[4][4];  // world -> light clip, reversed Z
    float dirToLight[3];  // world space, normalized
    float strength = 0.0f;
    uint32_t frame = 0;
};

struct State {
    bool initialized = false;
    bool failed = false;
    wgpu::Device device;
    gfx::DrawTypeId drawType = gfx::InvalidDrawType;
    MapPass map;
    WGPUTextureView bgDepth = nullptr;  // frame-pooled
    uint32_t bgDepthFrame = 0;
    bool replaying = false;  // game thread, inside pc_hd_shadows_render_map
    // Render worker only.
    uint64_t compositeKey = 0;
    wgpu::RenderPipeline composite, compositeDebug;
    WGPUBindGroupLayout compositeLayout = nullptr, compositeDebugLayout = nullptr;
};

// Never destroyed: the wgpu objects must not be released after Aurora shuts the device down.
State& g = *new State;

void composite_draw(const gfx::DrawContext& ctx, const wgpu::RenderPassEncoder& pass, const void* payload,
                    size_t payloadSize, void*);

bool init() {
    g.initialized = true;
    if (!gfx::uses_reversed_z()) {
        std::fprintf(stderr, "[pc] dynamic shadows: need Aurora's reversed Z, disabled\n");
        return false;
    }
    g.device = gfx::device();
    if (!g.device) {
        return false;
    }
    gfx::DrawTypeDescriptor drawDesc;
    drawDesc.label = "Shadow composite";
    drawDesc.draw = composite_draw;
    g.drawType = gfx::register_draw_type(drawDesc);
    return g.drawType != gfx::InvalidDrawType;
}

WGPUBindGroupEntry texture_entry(uint32_t binding, WGPUTextureView view) {
    WGPUBindGroupEntry e = WGPU_BIND_GROUP_ENTRY_INIT;
    e.binding = binding;
    e.textureView = view;
    return e;
}

WGPUBindGroupEntry uniform_entry(uint32_t binding, const wgpu::Buffer& buffer, uint32_t offset, uint32_t size) {
    WGPUBindGroupEntry e = WGPU_BIND_GROUP_ENTRY_INIT;
    e.binding = binding;
    e.buffer = buffer.Get();
    e.offset = offset;
    e.size = size;
    return e;
}

WGPUBindGroup make_bind_group(const wgpu::Device& device, WGPUBindGroupLayout layout,
                              std::initializer_list<WGPUBindGroupEntry> entries) {
    WGPUBindGroupDescriptor desc = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    desc.layout = layout;
    desc.entryCount = entries.size();
    desc.entries = entries.begin();
    return wgpuDeviceCreateBindGroup(device.Get(), &desc);
}

bool make_composite(const gfx::RenderTargetLayout& layout, bool blend, wgpu::RenderPipeline& out,
                    WGPUBindGroupLayout& outLayout) {
    wgpu::ShaderSourceWGSL wgsl;
    wgsl.code = kCompositeShader;
    wgpu::ShaderModuleDescriptor moduleDesc;
    moduleDesc.nextInChain = &wgsl;
    moduleDesc.label = "Shadow composite";
    const auto module = g.device.CreateShaderModule(&moduleDesc);
    // Multiply blend; the EFB alpha is left alone.
    wgpu::BlendState blendState;
    blendState.color = {wgpu::BlendOperation::Add, wgpu::BlendFactor::Dst, wgpu::BlendFactor::Zero};
    blendState.alpha = {wgpu::BlendOperation::Add, wgpu::BlendFactor::Zero, wgpu::BlendFactor::One};
    wgpu::ColorTargetState targets[gfx::MaxColorAttachments];
    for (uint32_t i = 0; i < layout.colorAttachmentCount; ++i) {
        targets[i].format = layout.colorAttachments[i].format;
        targets[i].writeMask = wgpu::ColorWriteMask::None;
    }
    targets[gfx::SceneColorAttachmentIndex].writeMask = blend ? wgpu::ColorWriteMask::All : wgpu::ColorWriteMask::Red |
                                                                                             wgpu::ColorWriteMask::Green |
                                                                                             wgpu::ColorWriteMask::Blue;
    if (blend) {
        targets[gfx::SceneColorAttachmentIndex].blend = &blendState;
    }
    wgpu::FragmentState fragment;
    fragment.module = module;
    fragment.entryPoint = "fs_main";
    fragment.targetCount = layout.colorAttachmentCount;
    fragment.targets = targets;
    // The depth state must match the EFB pass even though depth is never touched.
    wgpu::DepthStencilState depthStencil;
    depthStencil.format = layout.depthStencilFormat;
    depthStencil.depthWriteEnabled = wgpu::OptionalBool::False;
    depthStencil.depthCompare = wgpu::CompareFunction::Always;

    wgpu::RenderPipelineDescriptor desc;
    desc.label = blend ? "Shadow composite" : "Shadow composite (debug)";
    desc.vertex.module = module;
    desc.vertex.entryPoint = "vs_main";
    desc.primitive.topology = wgpu::PrimitiveTopology::TriangleList;
    if (layout.depthStencilFormat != wgpu::TextureFormat::Undefined) {
        desc.depthStencil = &depthStencil;
    }
    desc.multisample.count = layout.sampleCount;
    desc.fragment = &fragment;
    out = g.device.CreateRenderPipeline(&desc);
    if (!out) {
        return false;
    }
    outLayout = wgpuRenderPipelineGetBindGroupLayout(out.Get(), 0);
    return outLayout != nullptr;
}

// Render worker: inside the EFB pass, after the opaque lists.
void composite_draw(const gfx::DrawContext& ctx, const wgpu::RenderPassEncoder& pass, const void* payload,
                    size_t payloadSize, void*) {
    if (payloadSize != sizeof(CompositePayload)) {
        return;
    }
    CompositePayload d;
    std::memcpy(&d, payload, sizeof(d));
    if (!g.composite || g.compositeKey != ctx.layout.key) {
        for (WGPUBindGroupLayout* l : {&g.compositeLayout, &g.compositeDebugLayout}) {
            if (*l != nullptr) {
                wgpuBindGroupLayoutRelease(*l);
                *l = nullptr;
            }
        }
        g.composite = nullptr;
        g.compositeDebug = nullptr;
        if (!make_composite(ctx.layout, true, g.composite, g.compositeLayout) ||
            !make_composite(ctx.layout, false, g.compositeDebug, g.compositeDebugLayout)) {
            g.composite = nullptr;
            return;
        }
        g.compositeKey = ctx.layout.key;
    }
    WGPUBindGroup group = make_bind_group(ctx.device, d.debug ? g.compositeDebugLayout : g.compositeLayout,
                                          {texture_entry(0, d.sceneDepth), texture_entry(1, d.shadowMap),
                                           uniform_entry(2, ctx.uniformBuffer, d.uniformOffset, d.uniformSize),
                                           texture_entry(3, d.bgDepth)});
    if (group == nullptr) {
        return;
    }
    const auto& color = ctx.layout.colorAttachments[gfx::SceneColorAttachmentIndex];
    pass.SetPipeline(d.debug ? g.compositeDebug : g.composite);
    wgpuRenderPassEncoderSetBindGroup(pass.Get(), 0, group, 0, nullptr);
    pass.SetViewport(0.0f, 0.0f, (float)color.width, (float)color.height, 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, color.width, color.height);
    pass.Draw(3);
    wgpuBindGroupRelease(group);
}

// --- Matrices (row-major, game convention) ---

void mat_mul(const Mat4 a, const Mat4 b, Mat4 out) {
    Mat4 r;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            r[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j] + a[i][3] * b[3][j];
        }
    }
    std::memcpy(out, r, sizeof(Mat4));
}

void mat_from_affine(const Mtx m, Mat4 out) {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 4; ++c) {
            out[r][c] = m[r][c];
        }
    }
    out[3][0] = out[3][1] = out[3][2] = 0.0f;
    out[3][3] = 1.0f;
}

void store_column_major(const Mat4 m, float out[16]) {
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r < 4; ++r) {
            out[c * 4 + r] = m[r][c];
        }
    }
}

bool normalize(float v[3]) {
    const float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (!(len > 1e-6f) || !std::isfinite(len)) {
        return false;
    }
    v[0] /= len;
    v[1] /= len;
    v[2] /= len;
    return true;
}

void cross(const float a[3], const float b[3], float out[3]) {
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

// MTXLookAt: view space looks down -z.
void look_at(const float eye[3], const float target[3], const float up[3], Mat4 out) {
    float z[3] = {eye[0] - target[0], eye[1] - target[1], eye[2] - target[2]};
    normalize(z);
    float x[3];
    cross(up, z, x);
    normalize(x);
    float y[3];
    cross(z, x, y);
    const float* axes[3] = {x, y, z};
    for (int r = 0; r < 3; ++r) {
        out[r][0] = axes[r][0];
        out[r][1] = axes[r][1];
        out[r][2] = axes[r][2];
        out[r][3] = -(axes[r][0] * eye[0] + axes[r][1] * eye[1] + axes[r][2] * eye[2]);
    }
    out[3][0] = out[3][1] = out[3][2] = 0.0f;
    out[3][3] = 1.0f;
}

// C_MTXOrtho (GX clip z in [-1, 0]).
void ortho(float t, float b, float l, float r, float n, float f, Mat4 out) {
    std::memset(out, 0, sizeof(Mat4));
    out[0][0] = 2.0f / (r - l);
    out[0][3] = -(r + l) / (r - l);
    out[1][1] = 2.0f / (t - b);
    out[1][3] = -(t + b) / (t - b);
    out[2][2] = -1.0f / (f - n);
    out[2][3] = -f / (f - n);
    out[3][3] = 1.0f;
}

bool matrix_ready(const Mtx m) {
    float basis = 0.0f;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (!std::isfinite(m[r][c])) {
                return false;
            }
            if (c < 3) {
                basis += std::fabs(m[r][c]);
            }
        }
    }
    return basis > 0.001f;
}

// --- Light ---

float elevation_fade(float y) {
    // Fades shadows out as the light approaches the horizon (elevation below ~11 degrees).
    return std::clamp((y - 0.05f) / 0.15f, 0.0f, 1.0f);
}

// World-space direction toward the light and a strength factor; false = no shadows.
bool compute_light(const PcShadowOptions& opt, float outDir[3], float& outStrength) {
    stage_stag_info_class* stag = dComIfGp_getStageStagInfo();
    if (stag == nullptr) {
        return false;
    }
    const u32 type = dStage_stagInfo_GetSTType(stag);
    if (type == dStageType_OUTDOORS_e || type == dStageType_SEA_e) {
        // dScnKy_env_light_c::setSunpos: the sun sits at eye + (sin, -cos, -0.6 cos) * 80000 (the
        // moon opposite), rotating with the time of day (0..360, 15 per hour).
        const float time = dComIfGs_getTime();
        const float angle = (time > 15.0f ? time - 15.0f : time + 345.0f) * (3.14159265f / 180.0f);
        float sun[3] = {std::sin(angle) * 80000.0f, -std::cos(angle) * 80000.0f, std::cos(angle) * -48000.0f};
        if (!normalize(sun)) {
            return false;
        }
        const bool day = sun[1] > 0.0f;
        for (int i = 0; i < 3; ++i) {
            outDir[i] = day ? sun[i] : -sun[i];
        }
        outStrength = opt.strength * elevation_fade(outDir[1]) * (day ? 1.0f : 0.6f);
        return outStrength > 0.0f;
    }
    if (!opt.indoors) {
        return false;
    }
    // Interiors and dungeons: the room's base light (SetBaseLight), when the room has one.
    const int room = dComIfGp_roomControl_getStayNo();
    dStage_roomDt_c* roomDt = room >= 0 ? dComIfGp_roomControl_getStatusRoomDt(room) : nullptr;
    fopAc_ac_c* player = dComIfGp_getPlayer(0);
    if (roomDt == nullptr || roomDt->getLightVecInfo() == nullptr || player == nullptr) {
        return false;
    }
    const cXyz& light = dKy_getEnvlight().mBaseLightInfluence.mPos;
    float dir[3] = {light.x - player->current.pos.x, light.y - player->current.pos.y,
                    light.z - player->current.pos.z};
    if (!normalize(dir)) {
        return false;
    }
    std::memcpy(outDir, dir, sizeof(dir));
    outStrength = opt.strength * 0.7f * elevation_fade(outDir[1]);
    return outStrength > 0.0f;
}

struct LightCamera {
    Mat4 view;
    Mat4 proj;  // GC convention
    Mat4 vp;
};

// A fixed-radius ortho box around the visible play space, snapped to map texels.
void build_light_camera(const view_class* view, const float dirToLight[3], uint32_t mapSize, LightCamera& out) {
    const auto& inv = view->mInvViewMtx;
    const float eye[3] = {inv[0][3], inv[1][3], inv[2][3]};
    float forward[3] = {-inv[0][2], -inv[1][2], -inv[2][2]};
    if (!normalize(forward)) {
        forward[0] = forward[1] = 0.0f;
        forward[2] = -1.0f;
    }
    const float lookahead = std::min(kBoxRadius * 0.75f, kMaxLightLookahead);
    const float center[3] = {eye[0] + forward[0] * lookahead, eye[1] + forward[1] * lookahead,
                             eye[2] + forward[2] * lookahead};
    const float lightEye[3] = {center[0] + dirToLight[0] * kLightDistance, center[1] + dirToLight[1] * kLightDistance,
                               center[2] + dirToLight[2] * kLightDistance};
    const bool vertical = std::fabs(dirToLight[1]) > 0.99f;
    const float up[3] = {0.0f, vertical ? 0.0f : 1.0f, vertical ? 1.0f : 0.0f};
    look_at(lightEye, center, up, out.view);
    // Texel snapping keeps the shadow edges from crawling as the camera moves.
    const float unitsPerTexel = (2.0f * kBoxRadius) / (float)mapSize;
    out.view[0][3] = std::round(out.view[0][3] / unitsPerTexel) * unitsPerTexel;
    out.view[1][3] = std::round(out.view[1][3] / unitsPerTexel) * unitsPerTexel;
    ortho(kBoxRadius, -kBoxRadius, -kBoxRadius, kBoxRadius, kLightNear, kLightFar, out.proj);
    mat_mul(out.proj, out.view, out.vp);
}

uint32_t map_size(int quality) {
    return quality <= 0 ? 1024u : quality == 1 ? 2048u : 4096u;
}

// Maximum filter radius, in map texels.
float pcf_taps(int quality) {
    return quality <= 0 ? 2.0f : quality == 1 ? 2.5f : quality == 2 ? 3.5f : 4.0f;
}

}  // namespace

void pc_hd_shadows_render_map(const view_class* view) {
    g.map.ready = false;
    const PcShadowOptions opt = pc_display_shadow_options();
    if (!opt.enabled || g.failed || view == nullptr || !matrix_ready(view->mViewMtx) ||
        !matrix_ready(view->mInvViewMtx)) {
        return;
    }
    float dirToLight[3];
    float strength = 0.0f;
    if (!compute_light(opt, dirToLight, strength)) {
        return;
    }
    if (!g.initialized && !init()) {
        g.failed = true;
        return;
    }
    const uint32_t mapSize = map_size(opt.quality);
    LightCamera light;
    build_light_camera(view, dirToLight, mapSize, light);
    // The packets hold camera view-space matrices: undo the camera view in the projection.
    Mat4 invView, lightFromCamera, replayProj;
    mat_from_affine(view->mInvViewMtx, invView);
    mat_mul(light.view, invView, lightFromCamera);
    mat_mul(light.proj, lightFromCamera, replayProj);

    AuroraGXSync();
    if (gfx::is_offscreen()) {
        return;
    }
    f32 savedProjection[7];
    GXGetProjectionv(savedProjection);
    f32 savedViewport[6];
    GXGetViewportv(savedViewport);
    u32 savedScissor[4];
    GXGetScissor(&savedScissor[0], &savedScissor[1], &savedScissor[2], &savedScissor[3]);
    Mtx savedView;
    MTXCopy(j3dSys.getViewMtx(), savedView);

    if (!gfx::create_pass(mapSize, mapSize)) {
        return;
    }
    // WWPC_SHADOW_TIMING=1 (test runs): game-thread cost of the replay.
    static const bool s_timing = std::getenv("WWPC_SHADOW_TIMING") != nullptr;
    const auto t0 = std::chrono::steady_clock::now();
    J3DShape::resetVcdVatCache();
    j3dSys.setViewMtx(view->mViewMtx);
    GXSetProjectionFull(replayProj);
    GXSetViewport(0.0f, 0.0f, (float)mapSize, (float)mapSize, 0.0f, 1.0f);
    GXSetViewportRender(0.0f, 0.0f, (float)mapSize, (float)mapSize, 0.0f, 1.0f);
    GXSetScissorRender(0, 0, mapSize, mapSize);
    GXSetColorUpdate(GX_FALSE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    // The opaque lists the actors filled this frame: terrain, actors, the player and its items.
    g.replaying = true;
    dComIfGd_drawOpaListBG();
    dComIfGd_drawOpaList();
    dComIfGd_drawOpaListP0();
    dComIfGd_drawOpaListP1();
    g.replaying = false;
    j3dSys.reinitGX();
    J3DShape::resetVcdVatCache();

    gfx::ResolveDesc resolveDesc;
    resolveDesc.color = false;
    resolveDesc.depth = true;
    gfx::ResolvedTargets resolved;
    const bool ok = gfx::resolve_pass(resolveDesc, resolved) && resolved.depth;
    if (s_timing) {
        static double s_total = 0.0;
        static int s_count = 0;
        s_total += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (++s_count == 300) {
            std::fprintf(stderr, "[pc] dynamic shadows: replay %.3f ms/frame (game thread)\n", s_total / s_count);
            s_total = 0.0;
            s_count = 0;
        }
    }

    // Back to the state mDoGph_Painter set up for the 3D scene (j3dSys.reinitGX above turned the
    // alpha writes on): the EFB alpha must stay untouched until the shadow volumes and alpha
    // models mark it. With alpha writes on, the sky and terrain wrote their TEV alpha there and
    // drawAlphaBuffer then added the alpha-model color (the last torch's orange, stale after a
    // stage change) over those polygons: flat yellow wedges with straight edges.
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    j3dSys.setViewMtx(savedView);
    GXSetProjectionv(savedProjection);
    GXSetViewport(savedViewport[0], savedViewport[1], savedViewport[2], savedViewport[3], savedViewport[4],
                  savedViewport[5]);
    GXSetScissor(savedScissor[0], savedScissor[1], savedScissor[2], savedScissor[3]);
    if (!ok) {
        std::fprintf(stderr, "[pc] dynamic shadows: no shadow map depth, disabled\n");
        g.failed = true;
        return;
    }

    MapPass& m = g.map;
    m.shadowMap = resolved.depth.Get();
    m.mapSize = mapSize;
    // GX clip z in [-w, 0] -> reversed Z [0, w]: 1 nearest to the light.
    std::memcpy(m.lightVp, light.vp, sizeof(Mat4));
    for (int c = 0; c < 4; ++c) {
        m.lightVp[2][c] = -m.lightVp[2][c];
    }
    std::memcpy(m.dirToLight, dirToLight, sizeof(dirToLight));
    m.strength = strength;
    m.frame = gfx::current_frame();
    m.ready = true;
}

void pc_hd_shadows_apply(const view_class* view) {
    MapPass& m = g.map;
    if (!m.ready || m.frame != gfx::current_frame() || view == nullptr) {
        m.ready = false;
        return;
    }
    m.ready = false;
    const PcShadowOptions opt = pc_display_shadow_options();

    // Built from the GXSetProjection values: GX clip z in [-w, 0] -> WebGPU [0, w], reversed.
    const auto& p = view->mProjMtx;
    if (p[3][2] != -1.0f || p[0][0] == 0.0f || p[1][1] == 0.0f || p[2][3] == 0.0f || !(view->mFar > view->mNear)) {
        return;
    }
    AuroraGXSync();
    if (gfx::is_offscreen()) {
        return;
    }
    gfx::ResolveDesc resolveDesc;
    resolveDesc.color = false;
    resolveDesc.depth = true;
    gfx::ResolvedTargets resolved;
    if (!gfx::resolve_pass(resolveDesc, resolved) || !resolved.depth) {
        std::fprintf(stderr, "[pc] dynamic shadows: no depth snapshot, disabled\n");
        g.failed = true;
        return;
    }

    const float e = -p[2][2];
    const float f = -p[2][3];
    Mat4 proj = {};
    proj[0][0] = p[0][0];
    proj[0][2] = p[0][2];
    proj[1][1] = p[1][1];
    proj[1][2] = p[1][2];
    proj[2][2] = e;
    proj[2][3] = f;
    proj[3][2] = -1.0f;
    Mat4 invProj = {};
    invProj[0][0] = 1.0f / p[0][0];
    invProj[0][3] = p[0][2] / p[0][0];
    invProj[1][1] = 1.0f / p[1][1];
    invProj[1][3] = p[1][2] / p[1][1];
    invProj[2][3] = -1.0f;
    invProj[3][2] = 1.0f / f;
    invProj[3][3] = e / f;
    Mat4 invView;
    mat_from_affine(view->mInvViewMtx, invView);

    ShadowUniforms u{};
    store_column_major(invView, u.world_from_view);
    store_column_major(invProj, u.view_from_proj);
    store_column_major(proj, u.proj_from_view);
    store_column_major(m.lightVp, u.light_vp);
    const auto& v = view->mViewMtx;
    for (int r = 0; r < 3; ++r) {
        u.light_dir_view[r] = v[r][0] * m.dirToLight[0] + v[r][1] * m.dirToLight[1] + v[r][2] * m.dirToLight[2];
    }
    u.bias = kBias / (kLightFar - kLightNear);
    u.size[0] = u.size[1] = (float)m.mapSize;
    u.inv_size[0] = u.inv_size[1] = 1.0f / (float)m.mapSize;
    u.edge_fade_width = kEdgeFadeWidth;
    u.texel_world = 2.0f * kBoxRadius / (float)m.mapSize;
    u.normal_offset = u.texel_world;
    u.depth_range = kLightFar - kLightNear;
    u.strength = m.strength;
    u.pcf_taps = pcf_taps(opt.quality);
    u.contact_enabled = opt.contact ? 1.0f : 0.0f;
    u.contact_thickness = 25.0f;
    u.contact_length = 60.0f;
    u.debug_mode = (uint32_t)std::clamp(opt.debug, 0, 7);
    // Slightly cool shadows, as the game's own projected shadows.
    u.tint[0] = 0.0f;
    u.tint[1] = 0.03f;
    u.tint[2] = 0.12f;
    u.tint[3] = 1.0f;
    u.water[0] = pc_hd_water_level(view, &u.water[1]) ? 1.0f : 0.0f;
    const gfx::Range range = gfx::push_uniform(reinterpret_cast<const uint8_t*>(&u), sizeof(u));
    if (range.size == 0) {
        return;
    }
    WGPUTextureView bgDepth = static_cast<WGPUTextureView>(pc_hd_bg_depth_view());
    const CompositePayload dp{resolved.depth.Get(), m.shadowMap, bgDepth != nullptr ? bgDepth : resolved.depth.Get(),
                              range.offset, range.size, u.debug_mode};
    gfx::push_custom_draw(g.drawType, &dp, sizeof(dp));
}

bool pc_hd_shadows_replaying() {
    return g.replaying;
}

bool pc_hd_shadows_replace_game_shadows() {
    return g.map.ready && g.map.frame == gfx::current_frame() && !pc_display_shadow_options().gameShadows;
}

namespace {

WGPUTextureView snapshot_depth() {
    const bool shadows = g.map.ready && g.map.frame == gfx::current_frame();
    if ((!shadows && !pc_display_ao_options().enabled) || !gfx::uses_reversed_z()) {
        return nullptr;
    }
    AuroraGXSync();
    if (gfx::is_offscreen()) {
        return nullptr;
    }
    gfx::ResolveDesc resolveDesc;
    resolveDesc.color = false;
    resolveDesc.depth = true;
    gfx::ResolvedTargets resolved;
    if (!gfx::resolve_pass(resolveDesc, resolved) || !resolved.depth) {
        return nullptr;
    }
    return resolved.depth.Get();
}

}  // namespace

bool pc_hd_water_level(const view_class* view, float* level) {
    // The great sea is at y = 0 (daSea's waves when it runs, a flat BG plane around islands).
    *level = daSea_packet_c::BASE_HEIGHT;
    if (view != nullptr && daSea_ChkArea(view->mLookat.mEye.x, view->mLookat.mEye.z)) {
        return true;
    }
    stage_stag_info_class* stag = dComIfGp_getStageStagInfo();
    return stag != nullptr && dStage_stagInfo_GetSTType(stag) == dStageType_SEA_e;
}

void pc_hd_capture_bg_depth() {
    g.bgDepth = snapshot_depth();
    g.bgDepthFrame = gfx::current_frame();
}

void* pc_hd_bg_depth_view() {
    return g.bgDepthFrame == gfx::current_frame() ? g.bgDepth : nullptr;
}
