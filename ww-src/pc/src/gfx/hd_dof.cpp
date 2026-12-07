// Wind Waker HD-style depth of field and distance haze (see pc/include/pc/hd_effects.h).
//
// The HD remaster's signature look: the distant scenery goes soft (a gentle, tilt-shift-like blur)
// and takes on the color of the horizon mist (aerial perspective), so faraway islands read as far
// away while Link, the characters and everything near the camera stay crisp.
//
// Called after the translucent 3D lists (the sea, xlu models) and before the particles, so that
// flames, smoke and sparks drawn without depth are never blurred by the scenery behind them. The EFB
// color and depth are resolved, then a compute chain runs at half resolution:
//   1. downsample: each half-resolution pixel averages 2x2 scene pixels premultiplied by their blur
//      amount (circle of confusion, CoC: 0 = sharp, 1 = fully blurred; from the depth);
//   2. a horizontal then 3. a vertical Gaussian over that premultiplied image: in-focus pixels carry
//      no weight, so a sharp character never bleeds a halo into the blurred background.
// A fullscreen draw then mixes each pixel toward the blurred image by its own CoC and blends the
// distance haze (the sky's horizon "kasumi" color) over the scenery, never over the sky.
//
// Focus: everything nearer than a few times the camera-to-target distance stays sharp (the player,
// the character the camera looks at in a cutscene), the blur fades in beyond that. Off while aiming,
// in first person and through the telescope (the game's own focus effect is kept there), and the
// game's own distance blur (drawDepth) is skipped on the frames this one runs so they never double.
#include "pc/hd_effects.h"

#include "d/d_camera.h"
#include "d/d_com_inf_game.h"
#include "d/d_kankyo.h"
#include "d/d_kankyo_wether.h"
#include "d/d_stage.h"
#include "f_op/f_op_camera.h"
#include "f_op/f_op_view.h"
#include "m_Do/m_Do_machine.h"

#include <aurora/gfx.hpp>
#include <dolphin/gx/GXAurora.h>
#include <webgpu/webgpu.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace gfx = aurora::gfx;

namespace {

// --- Shaders ---

const char* const kCommon = R"(
struct Uniforms {
    proj: vec4f,   // x: p[2][2], y: p[2][3] (view z = y / (depth - x), reversed Z), z: aspect, w: half-res texel height
    dof: vec4f,    // x: blur start distance, y: full blur distance, z: max CoC (strength), w: sky CoC
    haze: vec4f,   // rgb: haze color (gamma), a: max haze amount (0 = off)
    haze2: vec4f,  // x: haze start distance, y: density (per unit), z: blur sigma (half-res pixels), w: unused
    flags: vec4u,  // x: debug view
    proj2: vec4f,  // x: p[0][0], y: p[0][2], z: p[1][1], w: p[1][2]
    row0: vec4f,   // view matrix rows (rotation): world = eye + v.x * row0 + v.y * row1 + v.z * row2
    row1: vec4f,
    row2: vec4f,
    eye: vec4f,    // xyz: camera position, w: sea level
    sun: vec4f,    // xyz: direction to the sun (world), w: sea glint strength (0 = off)
    time: vec4f,   // x: seconds (wrapped)
}

fn view_distance(d: f32) -> f32 {
    // Reversed Z: the cleared depth (0) is the sky, infinitely far.
    if d <= 1e-7 {
        return 1e9;
    }
    let z = uniforms.proj.y / (d - uniforms.proj.x);
    return select(1e9, -z, -z > 0.0);
}

fn coc_of(d: f32) -> f32 {
    if d <= 1e-7 {
        return uniforms.dof.w;
    }
    let t = smoothstep(uniforms.dof.x, uniforms.dof.y, view_distance(d));
    return t * uniforms.dof.z;
}
)";

const char* const kDownsampleShader = R"(
@group(0) @binding(0) var scene: texture_2d<f32>;
@group(0) @binding(1) var depth: texture_2d<f32>;
@group(0) @binding(2) var destination: texture_storage_2d<rgba16float, write>;
@group(0) @binding(3) var<uniform> uniforms: Uniforms;

@compute
@workgroup_size(8, 8, 1)
fn main(@builtin(global_invocation_id) global_id: vec3<u32>) {
    let size = textureDimensions(destination);
    if any(global_id.xy >= size) {
        return;
    }
    let full = vec2i(textureDimensions(scene)) - 1i;
    let base = vec2i(global_id.xy) * 2i;
    var sum = vec4f(0.0);
    for (var i = 0i; i < 4i; i++) {
        let p = clamp(base + vec2i(i % 2i, i / 2i), vec2i(0i), full);
        let c = textureLoad(scene, p, 0).rgb;
        let coc = coc_of(textureLoad(depth, p, 0).r);
        sum += vec4f(c * coc, coc);
    }
    let v = sum * 0.25;
    textureStore(destination, vec2i(global_id.xy), select(vec4f(0.0), v, v >= vec4f(0.0)));
}
)";

// Separable Gaussian over the premultiplied (color * CoC, CoC) image; DIRECTION is replaced in C++.
const char* const kBlurShader = R"(
@group(0) @binding(0) var source: texture_2d<f32>;
@group(0) @binding(1) var linear_sampler: sampler;
@group(0) @binding(2) var destination: texture_storage_2d<rgba16float, write>;
@group(0) @binding(3) var<uniform> uniforms: Uniforms;

const TAPS: i32 = 7;

@compute
@workgroup_size(8, 8, 1)
fn main(@builtin(global_invocation_id) global_id: vec3<u32>) {
    let size = textureDimensions(destination);
    if any(global_id.xy >= size) {
        return;
    }
    let texel = 1.0 / vec2f(size);
    let uv = (vec2f(global_id.xy) + 0.5) * texel;
    // 15 bilinear taps half a sigma apart: +-3.5 sigma.
    let stride = DIRECTION * texel * (uniforms.haze2.z * 0.5);
    var sum = vec4f(0.0);
    var total = 0.0;
    for (var i = -TAPS; i <= TAPS; i++) {
        let x = f32(i) * 0.5;
        let w = exp(-0.5 * x * x);
        sum += textureSampleLevel(source, linear_sampler, uv + stride * f32(i), 0.0) * w;
        total += w;
    }
    let v = sum / total;
    textureStore(destination, vec2i(global_id.xy), select(vec4f(0.0), v, v >= vec4f(0.0)));
}
)";

const char* const kCompositeShader = R"(
@group(0) @binding(0) var scene: texture_2d<f32>;
@group(0) @binding(1) var linear_sampler: sampler;
@group(0) @binding(2) var depth: texture_2d<f32>;
@group(0) @binding(3) var blurred: texture_2d<f32>;
@group(0) @binding(4) var<uniform> uniforms: Uniforms;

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

// Sun glint on the sea, toon style: crisp little sparkles plus a soft glare path toward the sun,
// from a procedural ripple normal on the (flat, screen-space reconstructed) sea surface.
fn sea_glint(uv: vec2f, d: f32, color: vec3f) -> vec3f {
    if uniforms.sun.w <= 0.0 || d <= 1e-7 {
        return color;
    }
    let z = uniforms.proj.y / (d - uniforms.proj.x);
    if !(z < 0.0) {
        return color;
    }
    let ndc = vec2f(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
    let v = vec3f((ndc.x * -z - uniforms.proj2.y * z) / uniforms.proj2.x,
                  (ndc.y * -z - uniforms.proj2.w * z) / uniforms.proj2.z, z);
    let world = uniforms.eye.xyz + v.x * uniforms.row0.xyz + v.y * uniforms.row1.xyz + v.z * uniforms.row2.xyz;
    let dist = -z;
    // On the sea surface (its waves move it a little), and sea colored: blue, not the white foam.
    if abs(world.y - uniforms.eye.w) > 15.0 + dist * 0.004 {
        return color;
    }
    if color.b < color.r + 0.12 || dot(color, vec3f(0.333)) > 0.8 {
        return color;
    }
    let t = uniforms.time.x;
    let q = world.xz;
    let k1 = vec2f(0.021, 0.013);
    let k2 = vec2f(-0.017, 0.024);
    let k3 = vec2f(0.043, -0.031);
    let grad = cos(dot(q, k1) + t * 1.1) * k1 + cos(dot(q, k2) + t * 1.4) * k2 + cos(dot(q, k3) + t * 2.1) * k3 * 0.6;
    let n = normalize(vec3f(-grad.x * 8.0, 1.0, -grad.y * 8.0));
    let view_dir = normalize(uniforms.eye.xyz - world);
    let r = reflect(-view_dir, n);
    let c = dot(r, uniforms.sun.xyz);
    let sparkle = smoothstep(0.9955, 0.998, c);
    let sheen = pow(max(c, 0.0), 48.0) * 0.22;
    let fade = 1.0 - smoothstep(22000.0, 45000.0, dist);
    let glint = uniforms.sun.w * (sparkle * 0.85 + sheen) * fade;
    return color + vec3f(1.0, 0.96, 0.84) * glint * (vec3f(1.0) - color * 0.6);
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    let max_coordinates = vec2i(textureDimensions(scene)) - 1i;
    let p = clamp(vec2i(in.position.xy), vec2i(0i), max_coordinates);
    var color = textureLoad(scene, p, 0).rgb;
    let d = textureLoad(depth, p, 0).r;
    let coc = coc_of(d);
    if coc > 0.002 {
        let b = textureSampleLevel(blurred, linear_sampler, in.uv, 0.0);
        if b.a > 1e-4 {
            let soft = min(b.rgb / b.a, vec3f(1.0));
            color = mix(color, soft, saturate(coc));
        }
    }
    var haze = 0.0;
    if uniforms.haze.a > 0.0 && d > 1e-7 {
        let dist = view_distance(d);
        haze = uniforms.haze.a * (1.0 - exp(-max(dist - uniforms.haze2.x, 0.0) * uniforms.haze2.y));
        color = mix(color, uniforms.haze.rgb, haze);
    }
    color = sea_glint(in.uv, d, color);
    if uniforms.flags.x == 1u {
        // Debug: blur amount in red, haze in blue, over a darkened picture.
        return vec4f(color * 0.35 + vec3f(coc, 0.0, haze * 2.0), 1.0);
    }
    return vec4f(select(vec3f(0.0), saturate(color), color >= vec3f(0.0)), 1.0);
}
)";

// --- State ---

struct DofUniforms {
    float proj[4];
    float dof[4];
    float haze[4];
    float haze2[4];
    uint32_t flags[4];
    float proj2[4];
    float row0[4];
    float row1[4];
    float row2[4];
    float eye[4];
    float sun[4];
    float time[4];
};
static_assert(sizeof(DofUniforms) == 192);

struct ComputePayload {
    WGPUTextureView scene;
    WGPUTextureView depth;
    WGPUTextureView half;
    WGPUTextureView blurH;
    WGPUTextureView blurV;
    uint32_t uniformOffset;
    uint32_t uniformSize;
    uint32_t width;
    uint32_t height;
};
static_assert(sizeof(ComputePayload) <= gfx::InlineDrawPayloadSize);
static_assert(std::is_trivially_copyable_v<ComputePayload>);

struct CompositePayload {
    WGPUTextureView scene;
    WGPUTextureView depth;
    WGPUTextureView blurred;
    uint32_t uniformOffset;
    uint32_t uniformSize;
    float trim;  // cutscene black bars: height of each one, fraction of the picture height
};
static_assert(sizeof(CompositePayload) <= gfx::InlineDrawPayloadSize);

struct Targets {
    uint32_t width = 0;
    uint32_t height = 0;
    wgpu::Texture half, blurH, blurV;
    wgpu::TextureView halfView, blurHView, blurVView;
};

struct Retired {
    Targets targets;
    int framesLeft = 0;
};

struct State {
    bool initialized = false;
    bool failed = false;
    wgpu::Device device;
    wgpu::ComputePipeline downsample, blurH, blurV;
    WGPUBindGroupLayout downsampleLayout = nullptr, blurHLayout = nullptr, blurVLayout = nullptr;
    wgpu::Sampler sampler;
    gfx::EncoderTaskId computeTask = gfx::InvalidEncoderTask;
    gfx::DrawTypeId drawType = gfx::InvalidDrawType;
    Targets targets;
    std::vector<Retired> retired;
    // Game thread.
    float amount = 0.0f;        // smoothed: 0 while aiming / first person / telescope, else 1
    float focus = 0.0f;         // smoothed focus distance
    bool ranThisFrame = false;  // the composite was queued this frame (the game's own blur is skipped)
    uint32_t ranFrame = 0;
    std::chrono::steady_clock::time_point last;
    bool haveLast = false;
    // Render worker only.
    bool chainOk = false;
    uint64_t compositeKey = 0;
    wgpu::RenderPipeline composite;
    WGPUBindGroupLayout compositeLayout = nullptr;
};

// Never destroyed: the wgpu objects must not be released after Aurora shuts the device down.
State& g = *new State;

wgpu::ShaderModule make_module(const char* label, const std::string& body) {
    const std::string source = std::string(kCommon) + body;
    wgpu::ShaderSourceWGSL wgsl;
    wgsl.code = source.c_str();
    wgpu::ShaderModuleDescriptor desc;
    desc.nextInChain = &wgsl;
    desc.label = label;
    return g.device.CreateShaderModule(&desc);
}

std::string blur_source(const char* direction) {
    std::string s = kBlurShader;
    const std::string key = "DIRECTION";
    for (size_t at = s.find(key); at != std::string::npos; at = s.find(key, at)) {
        s.replace(at, key.size(), direction);
    }
    return s;
}

bool make_compute(const char* label, const wgpu::ShaderModule& module, wgpu::ComputePipeline& out,
                  WGPUBindGroupLayout& outLayout) {
    wgpu::ComputePipelineDescriptor desc;
    desc.label = label;
    desc.compute.module = module;
    desc.compute.entryPoint = "main";
    out = g.device.CreateComputePipeline(&desc);
    if (!out) {
        return false;
    }
    outLayout = wgpuComputePipelineGetBindGroupLayout(out.Get(), 0);
    return outLayout != nullptr;
}

void encoder_task(const gfx::EncoderTaskContext& ctx, const wgpu::CommandEncoder& cmd, const void* payload,
                  size_t payloadSize, void*);
void composite_draw(const gfx::DrawContext& ctx, const wgpu::RenderPassEncoder& pass, const void* payload,
                    size_t payloadSize, void*);

bool init() {
    g.initialized = true;
    g.device = gfx::device();
    if (!g.device) {
        return false;
    }
    if (!make_compute("DoF downsample", make_module("DoF downsample", kDownsampleShader), g.downsample,
                      g.downsampleLayout) ||
        !make_compute("DoF blur H", make_module("DoF blur H", blur_source("vec2f(1.0, 0.0)")), g.blurH,
                      g.blurHLayout) ||
        !make_compute("DoF blur V", make_module("DoF blur V", blur_source("vec2f(0.0, 1.0)")), g.blurV,
                      g.blurVLayout)) {
        std::fprintf(stderr, "[pc] depth of field: compute pipelines failed, disabled\n");
        return false;
    }
    wgpu::SamplerDescriptor samplerDesc;
    samplerDesc.label = "DoF sampler";
    samplerDesc.magFilter = wgpu::FilterMode::Linear;
    samplerDesc.minFilter = wgpu::FilterMode::Linear;
    samplerDesc.addressModeU = wgpu::AddressMode::ClampToEdge;
    samplerDesc.addressModeV = wgpu::AddressMode::ClampToEdge;
    g.sampler = g.device.CreateSampler(&samplerDesc);
    if (!g.sampler) {
        return false;
    }
    gfx::EncoderTaskDescriptor taskDesc;
    taskDesc.label = "DoF chain";
    taskDesc.callback = encoder_task;
    g.computeTask = gfx::register_encoder_task_type(taskDesc);
    gfx::DrawTypeDescriptor drawDesc;
    drawDesc.label = "DoF composite";
    drawDesc.draw = composite_draw;
    g.drawType = gfx::register_draw_type(drawDesc);
    return g.computeTask != gfx::InvalidEncoderTask && g.drawType != gfx::InvalidDrawType;
}

bool ensure_targets(uint32_t width, uint32_t height) {
    if (g.targets.width == width && g.targets.height == height) {
        return true;
    }
    // Payloads of the frames in flight may still reference the old set.
    if (g.targets.width != 0) {
        g.retired.push_back({std::exchange(g.targets, Targets{}), 4});
    }
    auto create = [&](const char* label) {
        wgpu::TextureDescriptor desc;
        desc.label = label;
        desc.usage = wgpu::TextureUsage::StorageBinding | wgpu::TextureUsage::TextureBinding;
        desc.size = {width, height, 1};
        desc.format = wgpu::TextureFormat::RGBA16Float;
        return g.device.CreateTexture(&desc);
    };
    Targets t;
    t.half = create("DoF half");
    t.blurH = create("DoF blur H");
    t.blurV = create("DoF blur V");
    if (!t.half || !t.blurH || !t.blurV) {
        return false;
    }
    t.halfView = t.half.CreateView();
    t.blurHView = t.blurH.CreateView();
    t.blurVView = t.blurV.CreateView();
    t.width = width;
    t.height = height;
    g.targets = std::move(t);
    return true;
}

uint32_t div_ceil(uint32_t n, uint32_t d) {
    return (n + d - 1) / d;
}

WGPUBindGroupEntry texture_entry(uint32_t binding, WGPUTextureView view) {
    WGPUBindGroupEntry e = WGPU_BIND_GROUP_ENTRY_INIT;
    e.binding = binding;
    e.textureView = view;
    return e;
}

WGPUBindGroupEntry sampler_entry(uint32_t binding) {
    WGPUBindGroupEntry e = WGPU_BIND_GROUP_ENTRY_INIT;
    e.binding = binding;
    e.sampler = g.sampler.Get();
    return e;
}

WGPUBindGroupEntry buffer_entry(uint32_t binding, const wgpu::Buffer& buffer, uint32_t offset, uint32_t size) {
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

// Render worker: downsample + blur chain, between two EFB passes.
void encoder_task(const gfx::EncoderTaskContext& ctx, const wgpu::CommandEncoder& cmd, const void* payload,
                  size_t payloadSize, void*) {
    g.chainOk = false;
    if (payloadSize != sizeof(ComputePayload)) {
        return;
    }
    ComputePayload d;
    std::memcpy(&d, payload, sizeof(d));
    const auto& u = ctx.uniformBuffer;
    WGPUBindGroup groups[3] = {
        make_bind_group(ctx.device, g.downsampleLayout,
                        {texture_entry(0, d.scene), texture_entry(1, d.depth), texture_entry(2, d.half),
                         buffer_entry(3, u, d.uniformOffset, d.uniformSize)}),
        make_bind_group(ctx.device, g.blurHLayout,
                        {texture_entry(0, d.half), sampler_entry(1), texture_entry(2, d.blurH),
                         buffer_entry(3, u, d.uniformOffset, d.uniformSize)}),
        make_bind_group(ctx.device, g.blurVLayout,
                        {texture_entry(0, d.blurH), sampler_entry(1), texture_entry(2, d.blurV),
                         buffer_entry(3, u, d.uniformOffset, d.uniformSize)}),
    };
    const bool ok = groups[0] != nullptr && groups[1] != nullptr && groups[2] != nullptr;
    if (ok) {
        wgpu::ComputePassDescriptor passDesc;
        passDesc.label = "DoF chain";
        wgpu::ComputePassEncoder pass = cmd.BeginComputePass(&passDesc);
        WGPUComputePassEncoder p = pass.Get();
        const wgpu::ComputePipeline* pipelines[3] = {&g.downsample, &g.blurH, &g.blurV};
        for (int i = 0; i < 3; ++i) {
            pass.SetPipeline(*pipelines[i]);
            wgpuComputePassEncoderSetBindGroup(p, 0, groups[i], 0, nullptr);
            pass.DispatchWorkgroups(div_ceil(d.width, 8), div_ceil(d.height, 8), 1);
        }
        pass.End();
        g.chainOk = true;
    }
    for (WGPUBindGroup group : groups) {
        if (group != nullptr) {
            wgpuBindGroupRelease(group);
        }
    }
}

bool make_composite(const gfx::RenderTargetLayout& layout) {
    const auto module = make_module("DoF composite", kCompositeShader);
    // Replaces the scene color; the EFB alpha is left alone.
    wgpu::ColorTargetState targets[gfx::MaxColorAttachments];
    for (uint32_t i = 0; i < layout.colorAttachmentCount; ++i) {
        targets[i].format = layout.colorAttachments[i].format;
        targets[i].writeMask = wgpu::ColorWriteMask::None;
    }
    targets[gfx::SceneColorAttachmentIndex].writeMask =
        wgpu::ColorWriteMask::Red | wgpu::ColorWriteMask::Green | wgpu::ColorWriteMask::Blue;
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
    desc.label = "DoF composite";
    desc.vertex.module = module;
    desc.vertex.entryPoint = "vs_main";
    desc.primitive.topology = wgpu::PrimitiveTopology::TriangleList;
    if (layout.depthStencilFormat != wgpu::TextureFormat::Undefined) {
        desc.depthStencil = &depthStencil;
    }
    desc.multisample.count = layout.sampleCount;
    desc.fragment = &fragment;
    g.composite = g.device.CreateRenderPipeline(&desc);
    if (!g.composite) {
        return false;
    }
    g.compositeLayout = wgpuRenderPipelineGetBindGroupLayout(g.composite.Get(), 0);
    return g.compositeLayout != nullptr;
}

// Render worker: inside the EFB pass that follows the chain.
void composite_draw(const gfx::DrawContext& ctx, const wgpu::RenderPassEncoder& pass, const void* payload,
                    size_t payloadSize, void*) {
    if (payloadSize != sizeof(CompositePayload)) {
        return;
    }
    CompositePayload d;
    std::memcpy(&d, payload, sizeof(d));
    if (!g.chainOk) {
        return;
    }
    g.chainOk = false;  // one composite per chain
    if (!g.composite || g.compositeKey != ctx.layout.key) {
        if (g.compositeLayout != nullptr) {
            wgpuBindGroupLayoutRelease(g.compositeLayout);
            g.compositeLayout = nullptr;
        }
        g.composite = nullptr;
        if (!make_composite(ctx.layout)) {
            g.composite = nullptr;
            return;
        }
        g.compositeKey = ctx.layout.key;
    }
    WGPUBindGroup group = make_bind_group(ctx.device, g.compositeLayout,
                                          {texture_entry(0, d.scene), sampler_entry(1), texture_entry(2, d.depth),
                                           texture_entry(3, d.blurred),
                                           buffer_entry(4, ctx.uniformBuffer, d.uniformOffset, d.uniformSize)});
    if (group == nullptr) {
        return;
    }
    const auto& color = ctx.layout.colorAttachments[gfx::SceneColorAttachmentIndex];
    pass.SetPipeline(g.composite);
    wgpuRenderPassEncoderSetBindGroup(pass.Get(), 0, group, 0, nullptr);
    pass.SetViewport(0.0f, 0.0f, (float)color.width, (float)color.height, 0.0f, 1.0f);
    // Not over the cutscene black bars (the game's scissor leaves them black).
    const uint32_t trim = std::min((uint32_t)std::lround(d.trim * (float)color.height), color.height / 2);
    pass.SetScissorRect(0, trim, color.width, color.height - trim * 2);
    pass.Draw(3);
    wgpuBindGroupRelease(group);
}

float smoothstep(float edge0, float edge1, float x) {
    const float t = std::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// WWPC_DOF_AB=seconds (test runs): the effect alternates off/on every that many seconds (off first),
// for before/after screenshots of the same scene in one run.
bool ab_off() {
    static const double s_period = std::getenv("WWPC_DOF_AB") != nullptr ? std::atof(std::getenv("WWPC_DOF_AB")) : 0.0;
    if (s_period <= 0.0) {
        return false;
    }
    static const auto s_start = std::chrono::steady_clock::now();
    const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - s_start).count();
    return ((long long)(t / s_period) & 1) == 0;
}

// Aiming, first person, the telescope: the player looks at something far away on purpose.
bool player_aiming() {
    const u32 mask = daPyStts0_BOW_AIM_e | daPyStts0_SUBJECT_e | daPyStts0_HOOKSHOT_AIM_e | daPyStts0_ROPE_AIM_e |
                     daPyStts0_BOOMERANG_AIM_e | daPyStts0_TELESCOPE_LOOK_e;
    return dComIfGp_checkPlayerStatus0(0, mask) != 0;
}

// A sky (and so a horizon to haze toward): the stages that create the sun.
bool has_sky() {
    dScnKy_env_light_c& env = dKy_getEnvlight();
    if (!env.mbSunInitialized || env.mpSunPacket == nullptr || env.mbVrboxInvisible) {
        return false;
    }
    stage_stag_info_class* stag = dComIfGp_getStageStagInfo();
    return stag != nullptr && dStage_stagInfo_GetSTType(stag) != dStageType_MISC_e;
}

// The sea glint's strength this frame (0 = none) and the direction to the sun: day only, clear
// weather, the sun above the horizon, on the great sea.
float sea_glint_strength(const view_class* view, float dir[3], float* level) {
    if (!has_sky() || !pc_hd_water_level(view, level)) {
        return 0.0f;
    }
    dScnKy_env_light_c& env = dKy_getEnvlight();
    const float time = env.mCurTime;
    float presence = smoothstep(97.5f, 120.0f, time) * (1.0f - smoothstep(270.0f, 292.5f, time));
    if (env.mColpatWeather != 0) {
        return 0.0f;
    }
    if (env.mColpatCurr != 0) {
        presence *= 1.0f - std::clamp(env.mColPatBlend, 0.0f, 1.0f);
    }
    presence *= std::clamp(env.mpSunPacket->mSunAlpha, 0.0f, 1.0f);
    camera_process_class* camera = (camera_process_class*)dComIfGp_getCamera(0);
    if (!(presence > 0.01f) || camera == nullptr) {
        return 0.0f;
    }
    // dKyr_sun_move puts the sun 8000 units from camera 0's eye: anything else is stale.
    const cXyz& sunPos = env.mpSunPacket->mPos[0];
    const cXyz& eye = camera->view.mLookat.mEye;
    float v[3] = {sunPos.x - eye.x, sunPos.y - eye.y, sunPos.z - eye.z};
    const float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (!std::isfinite(len) || len < 6000.0f || len > 10000.0f) {
        return 0.0f;
    }
    for (int i = 0; i < 3; ++i) {
        dir[i] = v[i] / len;
    }
    // Low suns (afternoon, evening) give the long glittering path; none once it sets.
    return presence * smoothstep(0.0f, 0.08f, dir[1]);
}

void apply(const view_class* view) {
    for (auto it = g.retired.begin(); it != g.retired.end();) {
        it = --it->framesLeft <= 0 ? g.retired.erase(it) : it + 1;
    }
    const auto now = std::chrono::steady_clock::now();
    const float dt = g.haveLast ? std::clamp(std::chrono::duration<float>(now - g.last).count(), 0.0f, 0.25f) : 0.0f;
    g.last = now;
    g.haveLast = true;

    const PcDofOptions opt = pc_display_dof_options();
    const bool dofOn = opt.dof && opt.strength > 0.0f;
    const bool hazeOn = opt.haze && opt.hazeStrength > 0.0f;
    if ((!dofOn && !hazeOn && !opt.seaGlint) || g.failed || view == nullptr || ab_off()) {
        g.amount = 0.0f;
        g.focus = 0.0f;
        return;
    }
    const auto& p = view->mProjMtx;
    if (p[3][2] != -1.0f || p[0][0] == 0.0f || p[1][1] == 0.0f || p[2][3] == 0.0f) {
        return;  // not a perspective projection
    }
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (!std::isfinite(p[r][c])) {
                return;
            }
        }
    }

    // Fade the blur out while aiming / zoomed in (the telescope, zoomed cutscene cameras), in ~0.25 s.
    const float fovy = std::isfinite(view->mFovy) ? view->mFovy : 0.0f;
    float target = player_aiming() ? 0.0f : smoothstep(24.0f, 36.0f, fovy);
    const float k = dt > 0.0f ? 1.0f - std::exp(-dt / 0.12f) : 1.0f;
    g.amount += (target - g.amount) * k;
    if (g.amount < 0.01f && target == 0.0f) {
        g.amount = 0.0f;
    }

    // Focus: the camera's target (the player, or what a cutscene camera looks at).
    const cXyz& eye = view->mLookat.mEye;
    const cXyz& center = view->mLookat.mCenter;
    const float dx = center.x - eye.x, dy = center.y - eye.y, dz = center.z - eye.z;
    float focus = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (!std::isfinite(focus)) {
        focus = 600.0f;
    }
    focus = std::clamp(focus, 200.0f, 8000.0f);
    // Smoothed (no pumping when the camera zooms), but camera cuts jump straight to the new focus.
    if (g.focus <= 0.0f || std::fabs(focus - g.focus) > g.focus * 1.5f) {
        g.focus = focus;
    } else {
        g.focus += (focus - g.focus) * (dt > 0.0f ? 1.0f - std::exp(-dt / 0.3f) : 1.0f);
    }

    const bool sky = has_sky();
    const float dofAmount = dofOn ? g.amount : 0.0f;
    // The haze stays while aiming: it is the atmosphere, not a lens effect.
    const float hazeAmount = hazeOn && sky ? 1.0f : 0.0f;
    float sunDir[3] = {0.0f, 1.0f, 0.0f};
    float seaLevel = 0.0f;
    const float glint = opt.seaGlint ? sea_glint_strength(view, sunDir, &seaLevel) : 0.0f;
    if (dofAmount <= 0.0f && hazeAmount <= 0.0f && glint <= 0.0f) {
        return;
    }
    if (!g.initialized && !init()) {
        g.failed = true;
        return;
    }
    // Everything the game drew so far must be in Aurora's recorder before the pass break.
    AuroraGXSync();
    if (gfx::is_offscreen()) {
        return;
    }
    gfx::ResolveDesc resolveDesc;
    resolveDesc.color = true;
    resolveDesc.depth = true;
    gfx::ResolvedTargets resolved;
    if (!gfx::resolve_pass(resolveDesc, resolved) || !resolved.color || !resolved.depth) {
        std::fprintf(stderr, "[pc] depth of field: no color/depth snapshot, disabled\n");
        g.failed = true;
        return;
    }
    const uint32_t width = std::max(1u, resolved.width / 2);
    const uint32_t height = std::max(1u, resolved.height / 2);
    if (width < 16 || height < 16 || !ensure_targets(width, height)) {
        return;
    }

    DofUniforms u{};
    u.proj[0] = p[2][2];
    u.proj[1] = p[2][3];
    u.proj[2] = (float)resolved.width / (float)resolved.height;
    u.proj[3] = 1.0f / (float)height;
    // Sharp up to ~2.5x the focus distance (never under 1200 units: a house across the village stays
    // sharp), fully soft 5x farther. strength scales how soft "fully soft" is.
    const float strength = std::clamp(opt.strength, 0.0f, 2.0f);
    const float start = std::max(1200.0f, g.focus * 2.5f);
    u.dof[0] = start;
    u.dof[1] = start * 5.0f;
    u.dof[2] = dofAmount * std::min(1.0f, 0.6f + 0.4f * strength);
    u.dof[3] = u.dof[2] * 0.35f;  // the sky (clouds) a bit soft too, never as much as the islands
    // Haze: the horizon color of the sky dome, cooled a little toward a pale blue.
    if (hazeAmount > 0.0f) {
        dScnKy_env_light_c& env = dKy_getEnvlight();
        const GXColorS10& c = env.mVrKasumiMaeColor;
        const float rgb[3] = {std::clamp(c.r / 255.0f, 0.0f, 1.0f), std::clamp(c.g / 255.0f, 0.0f, 1.0f),
                              std::clamp(c.b / 255.0f, 0.0f, 1.0f)};
        const float blue[3] = {0.66f, 0.80f, 0.95f};
        for (int i = 0; i < 3; ++i) {
            u.haze[i] = rgb[i] * 0.8f + blue[i] * 0.2f;
        }
        u.haze[3] = 0.5f * std::clamp(opt.hazeStrength, 0.0f, 2.0f);
        u.haze2[0] = 2500.0f;
        u.haze2[1] = 1.0f / 16000.0f;
    }
    // Blur radius: ~1.2% of the picture height per sigma at strength 1 (resolution independent).
    u.haze2[2] = std::max(0.5f, (float)height * 0.012f * std::max(strength, 0.25f));
    u.flags[0] = (uint32_t)std::clamp(opt.debug, 0, 1);
    u.proj2[0] = p[0][0];
    u.proj2[1] = p[0][2];
    u.proj2[2] = p[1][1];
    u.proj2[3] = p[1][2];
    for (int c = 0; c < 3; ++c) {
        u.row0[c] = view->mViewMtx[0][c];
        u.row1[c] = view->mViewMtx[1][c];
        u.row2[c] = view->mViewMtx[2][c];
        u.sun[c] = sunDir[c];
    }
    u.eye[0] = view->mLookat.mEye.x;
    u.eye[1] = view->mLookat.mEye.y;
    u.eye[2] = view->mLookat.mEye.z;
    u.eye[3] = seaLevel;
    u.sun[3] = glint;
    {
        static const auto s_start = now;
        u.time[0] = std::fmod(std::chrono::duration<float>(now - s_start).count(), 6283.1853f);
    }

    static const bool s_log = std::getenv("WWPC_LOG_DOF") != nullptr;
    if (s_log) {
        static auto s_lastLog = now;
        if (std::chrono::duration<float>(now - s_lastLog).count() > 1.0f) {
            s_lastLog = now;
            std::fprintf(stderr, "[pc] dof: %ux%u focus %.0f start %.0f amount %.2f haze %.2f (%.2f %.2f %.2f) fovy %.1f\n",
                         resolved.width, resolved.height, g.focus, u.dof[0], dofAmount, u.haze[3], u.haze[0], u.haze[1], u.haze[2], fovy);
        }
    }

    const gfx::Range range = gfx::push_uniform(reinterpret_cast<const uint8_t*>(&u), sizeof(u));
    if (range.size == 0) {
        return;
    }
    ComputePayload cp{};
    cp.scene = resolved.color.Get();
    cp.depth = resolved.depth.Get();
    cp.half = g.targets.halfView.Get();
    cp.blurH = g.targets.blurHView.Get();
    cp.blurV = g.targets.blurVView.Get();
    cp.uniformOffset = range.offset;
    cp.uniformSize = range.size;
    cp.width = width;
    cp.height = height;
    if (!gfx::push_encoder_task(g.computeTask, &cp, sizeof(cp))) {
        return;
    }
    float trim = 0.0f;
    if (dCamera_c* camera = dCam_getBody(); camera != nullptr && mDoMch_render_c::getEfbHeight() > 0) {
        trim = std::clamp(camera->TrimHeight() / (float)mDoMch_render_c::getEfbHeight(), 0.0f, 0.5f);
    }
    const CompositePayload dp{resolved.color.Get(), resolved.depth.Get(), g.targets.blurVView.Get(), range.offset,
                              range.size, trim};
    if (gfx::push_custom_draw(g.drawType, &dp, sizeof(dp)) && dofAmount > 0.0f) {
        g.ranThisFrame = true;
        g.ranFrame = gfx::current_frame();
    }
}

}  // namespace

// WWPC_HD_STRESS=N (benchmarks only, the picture is wrong): the effect runs N times per frame, so its
// GPU cost shows in the frame rate even when the frame is far under budget.
void pc_hd_dof_apply(const view_class* view) {
    static const int s_repeat = std::getenv("WWPC_HD_STRESS") != nullptr ? std::max(1, std::atoi(std::getenv("WWPC_HD_STRESS"))) : 1;
    g.ranThisFrame = false;
    for (int i = 0; i < s_repeat; ++i) {
        apply(view);
    }
}

bool pc_hd_dof_replaces_game_blur() {
    return g.ranThisFrame && g.ranFrame == gfx::current_frame();
}
