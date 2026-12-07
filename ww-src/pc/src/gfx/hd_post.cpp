// Edge antialiasing and sharpening (see pc/include/pc/hd_effects.h).
//
// At the end of the 3D scene (before the sun rays and the bloom, which are soft and must not be
// sharpened), the EFB color is resolved and:
//   1. FXAA (Lottes, FXAA 3.11 "quality", reimplemented) runs in a compute pass at full resolution.
//      MSAA already smooths geometry edges; what it cannot touch is the inside of alpha-tested
//      textures (grass, foliage, Link's hair, fences, sails' ropes) and the shimmering of thin
//      high-contrast texels. FXAA only acts where the local luma contrast is high, so on top of
//      MSAA it mostly finds exactly those cut-out edges;
//   2. a fullscreen draw applies contrast-adaptive sharpening (after AMD FidelityFX CAS, MIT,
//      reimplemented) over the FXAA output and writes it over the EFB color (alpha kept). CAS
//      sharpens the low-resolution GameCube textures, magnified on a PC screen, by how much
//      headroom each pixel has, so flat toon areas and already-crisp edges are left alone and no
//      halos appear: it restores the detail FXAA and the bilinear filtering soften.
#include "pc/hd_effects.h"

#include <aurora/gfx.hpp>
#include <dolphin/gx/GXAurora.h>
#include <webgpu/webgpu.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstdio>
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
    inv_size: vec2f,  // 1 / scene size in pixels
    sharpness: f32,   // 0..1
    sharpen: u32,
    fxaa: u32,
    debug_view: u32,  // 1 = FXAA edges in red
    edge_threshold: f32,     // minimum local contrast, relative to the max luma
    edge_threshold_min: f32, // darks: ignore below this absolute contrast
    subpix: f32,             // subpixel aliasing removal amount
    _pad0: f32,
}

fn luma(c: vec3f) -> f32 {
    return dot(c, vec3f(0.299, 0.587, 0.114));
}
)";

const char* const kFxaaShader = R"(
@group(0) @binding(0) var scene: texture_2d<f32>;
@group(0) @binding(1) var linear_sampler: sampler;
@group(0) @binding(2) var destination: texture_storage_2d<rgba8unorm, write>;
@group(0) @binding(3) var<uniform> uniforms: Uniforms;


fn load_luma(p: vec2i) -> f32 {
    let size = vec2i(textureDimensions(scene));
    return luma(textureLoad(scene, clamp(p, vec2i(0i), size - 1i), 0i).rgb);
}

fn sample_luma(uv: vec2f) -> f32 {
    return luma(textureSampleLevel(scene, linear_sampler, uv, 0.0).rgb);
}

@compute
@workgroup_size(8, 8, 1)
fn main(@builtin(global_invocation_id) global_id: vec3<u32>) {
    let size = textureDimensions(destination);
    if any(global_id.xy >= size) {
        return;
    }
    let p = vec2i(global_id.xy);
    let center = textureLoad(scene, p, 0i);
    let uv = (vec2f(p) + 0.5) * uniforms.inv_size;
    let m = luma(center.rgb);
    let n = load_luma(p + vec2i(0i, -1i));
    let s = load_luma(p + vec2i(0i, 1i));
    let e = load_luma(p + vec2i(1i, 0i));
    let w = load_luma(p + vec2i(-1i, 0i));
    let range_max = max(m, max(max(n, s), max(e, w)));
    let range_min = min(m, min(min(n, s), min(e, w)));
    let range = range_max - range_min;
    if range < max(uniforms.edge_threshold_min, range_max * uniforms.edge_threshold) {
        textureStore(destination, p, vec4f(center.rgb, 1.0));
        return;
    }
    let nw = load_luma(p + vec2i(-1i, -1i));
    let ne = load_luma(p + vec2i(1i, -1i));
    let sw = load_luma(p + vec2i(-1i, 1i));
    let se = load_luma(p + vec2i(1i, 1i));

    // Subpixel blend amount from the 3x3 low-pass.
    let average = (2.0 * (n + s + e + w) + nw + ne + sw + se) / 12.0;
    let subpix_a = saturate(abs(average - m) / range);
    let subpix_b = smoothstep(0.0, 1.0, subpix_a);
    let subpix = subpix_b * subpix_b * uniforms.subpix;

    // Edge orientation.
    let edge_h = abs(nw + ne - 2.0 * n) + 2.0 * abs(w + e - 2.0 * m) + abs(sw + se - 2.0 * s);
    let edge_v = abs(nw + sw - 2.0 * w) + 2.0 * abs(n + s - 2.0 * m) + abs(ne + se - 2.0 * e);
    let horizontal = edge_h >= edge_v;
    var step_length = select(uniforms.inv_size.x, uniforms.inv_size.y, horizontal);
    let luma_neg = select(w, n, horizontal);
    let luma_pos = select(e, s, horizontal);
    let gradient_neg = abs(luma_neg - m);
    let gradient_pos = abs(luma_pos - m);
    var luma_local_average: f32;
    var gradient: f32;
    if gradient_neg >= gradient_pos {
        step_length = -step_length;
        luma_local_average = 0.5 * (luma_neg + m);
        gradient = gradient_neg;
    } else {
        luma_local_average = 0.5 * (luma_pos + m);
        gradient = gradient_pos;
    }
    var edge_uv = uv;
    if horizontal {
        edge_uv.y += step_length * 0.5;
    } else {
        edge_uv.x += step_length * 0.5;
    }
    let along = select(vec2f(0.0, uniforms.inv_size.y), vec2f(uniforms.inv_size.x, 0.0), horizontal);
    let gradient_scaled = gradient * 0.25;

    // Walk both ways along the edge until its end (luma leaves the local average).
    var steps = array<f32, 10>(1.0, 1.0, 1.0, 1.0, 1.5, 2.0, 2.0, 2.0, 4.0, 8.0);
    var uv_neg = edge_uv - along;
    var uv_pos = edge_uv + along;
    var end_neg = sample_luma(uv_neg) - luma_local_average;
    var end_pos = sample_luma(uv_pos) - luma_local_average;
    var done_neg = abs(end_neg) >= gradient_scaled;
    var done_pos = abs(end_pos) >= gradient_scaled;
    for (var i = 1; i < 10; i++) {
        if done_neg && done_pos {
            break;
        }
        if !done_neg {
            uv_neg -= along * steps[i];
            end_neg = sample_luma(uv_neg) - luma_local_average;
            done_neg = abs(end_neg) >= gradient_scaled;
        }
        if !done_pos {
            uv_pos += along * steps[i];
            end_pos = sample_luma(uv_pos) - luma_local_average;
            done_pos = abs(end_pos) >= gradient_scaled;
        }
    }
    let distance_neg = select(uv.y - uv_neg.y, uv.x - uv_neg.x, horizontal);
    let distance_pos = select(uv_pos.y - uv.y, uv_pos.x - uv.x, horizontal);
    let nearest_neg = distance_neg < distance_pos;
    let distance_min = min(distance_neg, distance_pos);
    let edge_length = distance_neg + distance_pos;
    // Only blend when the nearest edge end goes the other way than the center.
    let center_smaller = (m - luma_local_average) < 0.0;
    let correct = (select(end_pos, end_neg, nearest_neg) < 0.0) != center_smaller;
    let edge_offset = select(0.0, -distance_min / edge_length + 0.5, correct);
    let offset = max(edge_offset, subpix);

    var final_uv = uv;
    if horizontal {
        final_uv.y += offset * step_length;
    } else {
        final_uv.x += offset * step_length;
    }
    var color = textureSampleLevel(scene, linear_sampler, final_uv, 0.0).rgb;
    if uniforms.debug_view != 0u {
        color = mix(color, vec3f(1.0, 0.0, 0.0), 0.7);
    }
    textureStore(destination, p, vec4f(color, 1.0));
}
)";

const char* const kCompositeShader = R"(
@group(0) @binding(0) var source: texture_2d<f32>;
@group(0) @binding(3) var<uniform> uniforms: Uniforms;

struct VertexOutput {
    @builtin(position) position: vec4f,
}

@vertex
fn vs_main(@builtin(vertex_index) index: u32) -> VertexOutput {
    var out: VertexOutput;
    let uv = vec2f(f32((index << 1u) & 2u), f32(index & 2u));
    out.position = vec4f(uv * vec2f(2.0, -2.0) + vec2f(-1.0, 1.0), 0.0, 1.0);
    return out;
}

fn fetch(p: vec2i) -> vec3f {
    let size = vec2i(textureDimensions(source));
    return textureLoad(source, clamp(p, vec2i(0i), size - 1i), 0).rgb;
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    let p = vec2i(in.position.xy);
    let e = fetch(p);
    if uniforms.sharpen == 0u {
        return vec4f(e, 1.0);
    }
    //  a b c
    //  d e f
    //  g h i
    let a = fetch(p + vec2i(-1i, -1i));
    let b = fetch(p + vec2i(0i, -1i));
    let c = fetch(p + vec2i(1i, -1i));
    let d = fetch(p + vec2i(-1i, 0i));
    let f = fetch(p + vec2i(1i, 0i));
    let g = fetch(p + vec2i(-1i, 1i));
    let h = fetch(p + vec2i(0i, 1i));
    let i = fetch(p + vec2i(1i, 1i));
    // Soft min and max over the cross and the full 3x3 (CAS).
    var mn = min(min(min(d, e), min(f, b)), h);
    mn += min(mn, min(min(a, c), min(g, i)));
    var mx = max(max(max(d, e), max(f, b)), h);
    mx += max(mx, max(max(a, c), max(g, i)));
    // Sharpening amount from how much room the pixel has before clipping.
    let amp = sqrt(saturate(min(mn, vec3f(2.0) - mx) / max(mx, vec3f(1e-5))));
    let peak = -1.0 / mix(8.0, 5.0, saturate(uniforms.sharpness));
    let weight = amp * peak;
    let color = ((b + d + f + h) * weight + e) / (vec3f(1.0) + 4.0 * weight);
    return vec4f(saturate(color), 1.0);
}
)";

// --- State ---

// Mirror of the WGSL Uniforms struct.
struct PostUniforms {
    float invSize[2];
    float sharpness;
    uint32_t sharpen;
    uint32_t fxaa;
    uint32_t debugView;
    float edgeThreshold;
    float edgeThresholdMin;
    float subpix;
    float pad;
};
static_assert(sizeof(PostUniforms) == 40);

struct ComputePayload {
    WGPUTextureView scene;
    WGPUTextureView output;
    uint32_t uniformOffset;
    uint32_t uniformSize;
    uint32_t width;
    uint32_t height;
};
static_assert(sizeof(ComputePayload) <= gfx::InlineDrawPayloadSize);
static_assert(std::is_trivially_copyable_v<ComputePayload>);

struct CompositePayload {
    WGPUTextureView source;
    uint32_t uniformOffset;
    uint32_t uniformSize;
};
static_assert(sizeof(CompositePayload) <= gfx::InlineDrawPayloadSize);

struct Targets {
    uint32_t width = 0;
    uint32_t height = 0;
    wgpu::Texture fxaa;
    wgpu::TextureView fxaaView;
};

struct Retired {
    Targets targets;
    int framesLeft = 0;
};

struct State {
    bool initialized = false;
    bool failed = false;
    wgpu::Device device;
    wgpu::ComputePipeline fxaa;
    WGPUBindGroupLayout fxaaLayout = nullptr;
    wgpu::Sampler sampler;
    gfx::EncoderTaskId computeTask = gfx::InvalidEncoderTask;
    gfx::DrawTypeId drawType = gfx::InvalidDrawType;
    Targets targets;
    std::vector<Retired> retired;
    // Render worker only.
    uint64_t compositeKey = 0;
    wgpu::RenderPipeline composite;
    WGPUBindGroupLayout compositeLayout = nullptr;
};

// Never destroyed: the wgpu objects must not be released after Aurora shuts the device down.
State& g = *new State;

wgpu::ShaderModule make_module(const char* label, const char* body) {
    const std::string source = std::string(kCommon) + body;
    wgpu::ShaderSourceWGSL wgsl;
    wgsl.code = source.c_str();
    wgpu::ShaderModuleDescriptor desc;
    desc.nextInChain = &wgsl;
    desc.label = label;
    return g.device.CreateShaderModule(&desc);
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
    wgpu::ComputePipelineDescriptor desc;
    desc.label = "FXAA";
    desc.compute.module = make_module("FXAA", kFxaaShader);
    desc.compute.entryPoint = "main";
    g.fxaa = g.device.CreateComputePipeline(&desc);
    if (!g.fxaa || (g.fxaaLayout = wgpuComputePipelineGetBindGroupLayout(g.fxaa.Get(), 0)) == nullptr) {
        std::fprintf(stderr, "[pc] FXAA: compute pipeline failed, disabled\n");
        return false;
    }
    wgpu::SamplerDescriptor samplerDesc;
    samplerDesc.label = "FXAA sampler";
    samplerDesc.magFilter = wgpu::FilterMode::Linear;
    samplerDesc.minFilter = wgpu::FilterMode::Linear;
    samplerDesc.addressModeU = wgpu::AddressMode::ClampToEdge;
    samplerDesc.addressModeV = wgpu::AddressMode::ClampToEdge;
    g.sampler = g.device.CreateSampler(&samplerDesc);
    if (!g.sampler) {
        return false;
    }
    gfx::EncoderTaskDescriptor taskDesc;
    taskDesc.label = "FXAA";
    taskDesc.callback = encoder_task;
    g.computeTask = gfx::register_encoder_task_type(taskDesc);
    gfx::DrawTypeDescriptor drawDesc;
    drawDesc.label = "Sharpen composite";
    drawDesc.draw = composite_draw;
    g.drawType = gfx::register_draw_type(drawDesc);
    return g.computeTask != gfx::InvalidEncoderTask && g.drawType != gfx::InvalidDrawType;
}

bool ensure_targets(uint32_t width, uint32_t height) {
    if (g.targets.width == width && g.targets.height == height) {
        return true;
    }
    if (g.targets.width != 0) {
        g.retired.push_back({std::exchange(g.targets, Targets{}), 4});
    }
    wgpu::TextureDescriptor desc;
    desc.label = "FXAA output";
    desc.usage = wgpu::TextureUsage::StorageBinding | wgpu::TextureUsage::TextureBinding;
    desc.size = {width, height, 1};
    desc.format = wgpu::TextureFormat::RGBA8Unorm;
    Targets t;
    t.fxaa = g.device.CreateTexture(&desc);
    if (!t.fxaa) {
        return false;
    }
    t.fxaaView = t.fxaa.CreateView();
    t.width = width;
    t.height = height;
    g.targets = std::move(t);
    return true;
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

// Render worker: FXAA, between two EFB passes.
void encoder_task(const gfx::EncoderTaskContext& ctx, const wgpu::CommandEncoder& cmd, const void* payload,
                  size_t payloadSize, void*) {
    if (payloadSize != sizeof(ComputePayload)) {
        return;
    }
    ComputePayload d;
    std::memcpy(&d, payload, sizeof(d));
    WGPUBindGroup group = make_bind_group(ctx.device, g.fxaaLayout,
                                          {texture_entry(0, d.scene), sampler_entry(1), texture_entry(2, d.output),
                                           uniform_entry(3, ctx.uniformBuffer, d.uniformOffset, d.uniformSize)});
    if (group == nullptr) {
        return;
    }
    wgpu::ComputePassDescriptor passDesc;
    passDesc.label = "FXAA";
    wgpu::ComputePassEncoder pass = cmd.BeginComputePass(&passDesc);
    pass.SetPipeline(g.fxaa);
    wgpuComputePassEncoderSetBindGroup(pass.Get(), 0, group, 0, nullptr);
    pass.DispatchWorkgroups((d.width + 7) / 8, (d.height + 7) / 8, 1);
    pass.End();
    wgpuBindGroupRelease(group);
}

bool make_composite(const gfx::RenderTargetLayout& layout) {
    const auto module = make_module("Sharpen composite", kCompositeShader);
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
    desc.label = "Sharpen composite";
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

// Render worker: inside the EFB pass that follows FXAA.
void composite_draw(const gfx::DrawContext& ctx, const wgpu::RenderPassEncoder& pass, const void* payload,
                    size_t payloadSize, void*) {
    if (payloadSize != sizeof(CompositePayload)) {
        return;
    }
    CompositePayload d;
    std::memcpy(&d, payload, sizeof(d));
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
                                          {texture_entry(0, d.source),
                                           uniform_entry(3, ctx.uniformBuffer, d.uniformOffset, d.uniformSize)});
    if (group == nullptr) {
        return;
    }
    const auto& color = ctx.layout.colorAttachments[gfx::SceneColorAttachmentIndex];
    pass.SetPipeline(g.composite);
    wgpuRenderPassEncoderSetBindGroup(pass.Get(), 0, group, 0, nullptr);
    pass.SetViewport(0.0f, 0.0f, (float)color.width, (float)color.height, 0.0f, 1.0f);
    pass.SetScissorRect(0, 0, color.width, color.height);
    pass.Draw(3);
    wgpuBindGroupRelease(group);
}

// WWPC_HD_AB=seconds (test runs): the effect alternates off/on every that many seconds (off first),
// for before/after screenshots of the same scene in one run.
bool ab_off() {
    static const double s_period = std::getenv("WWPC_HD_AB") != nullptr ? std::atof(std::getenv("WWPC_HD_AB")) : 0.0;
    if (s_period <= 0.0) {
        return false;
    }
    static const auto s_start = std::chrono::steady_clock::now();
    const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - s_start).count();
    return ((long long)(t / s_period) & 1) == 0;
}

}  // namespace

namespace {
void apply() {
    for (auto it = g.retired.begin(); it != g.retired.end();) {
        it = --it->framesLeft <= 0 ? g.retired.erase(it) : it + 1;
    }
    const PcPostOptions opt = pc_display_post_options();
    const bool sharpen = opt.sharpen && opt.sharpness > 0.0f;
    if ((!opt.fxaa && !sharpen) || g.failed || ab_off()) {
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
    resolveDesc.depth = false;
    gfx::ResolvedTargets resolved;
    if (!gfx::resolve_pass(resolveDesc, resolved) || !resolved.color) {
        std::fprintf(stderr, "[pc] FXAA/sharpen: no color snapshot, disabled\n");
        g.failed = true;
        return;
    }
    if (resolved.width < 16 || resolved.height < 16 || (opt.fxaa && !ensure_targets(resolved.width, resolved.height))) {
        return;
    }
    PostUniforms u{};
    u.invSize[0] = 1.0f / (float)resolved.width;
    u.invSize[1] = 1.0f / (float)resolved.height;
    u.sharpness = std::clamp(opt.sharpness, 0.0f, 1.0f);
    u.sharpen = sharpen ? 1u : 0u;
    u.fxaa = opt.fxaa ? 1u : 0u;
    u.debugView = opt.debug != 0 ? 1u : 0u;
    // With MSAA the geometry edges are already smooth: FXAA then only takes the strong stair-steps
    // MSAA cannot reach (alpha-tested cut-outs, specular texels) and leaves texture detail alone.
    // Without MSAA, FXAA's own "quality" defaults.
    if (gfx::sample_count() >= 4) {
        u.edgeThreshold = 0.25f;
        u.edgeThresholdMin = 0.0833f;
        u.subpix = 0.25f;
    } else if (gfx::sample_count() >= 2) {
        u.edgeThreshold = 0.166f;
        u.edgeThresholdMin = 0.0625f;
        u.subpix = 0.5f;
    } else {
        u.edgeThreshold = 0.125f;
        u.edgeThresholdMin = 0.0312f;
        u.subpix = 0.75f;
    }
    const gfx::Range range = gfx::push_uniform(reinterpret_cast<const uint8_t*>(&u), sizeof(u));
    if (range.size == 0) {
        return;
    }
    WGPUTextureView source = resolved.color.Get();
    if (opt.fxaa) {
        ComputePayload cp{resolved.color.Get(), g.targets.fxaaView.Get(), range.offset, range.size,
                          resolved.width, resolved.height};
        if (!gfx::push_encoder_task(g.computeTask, &cp, sizeof(cp))) {
            return;
        }
        source = g.targets.fxaaView.Get();
    }
    const CompositePayload dp{source, range.offset, range.size};
    gfx::push_custom_draw(g.drawType, &dp, sizeof(dp));
}
}  // namespace

// WWPC_HD_STRESS=N (benchmarks only, the picture is wrong): the effect runs N times per frame, so its
// GPU cost shows in the frame rate even when the frame is far under budget.
void pc_hd_post_apply() {
    // WWPC_LOG_FPS=1 (test runs): average 3D frame rate every 5 seconds.
    static const bool s_logFps = std::getenv("WWPC_LOG_FPS") != nullptr;
    if (s_logFps) {
        using Clock = std::chrono::steady_clock;
        static Clock::time_point s_start = Clock::now();
        static int s_frames = 0;
        ++s_frames;
        const double seconds = std::chrono::duration<double>(Clock::now() - s_start).count();
        if (seconds >= 5.0) {
            std::fprintf(stderr, "[pc] fps: %.1f\n", s_frames / seconds);
            s_start = Clock::now();
            s_frames = 0;
        }
    }
    static const int s_repeat = std::getenv("WWPC_HD_STRESS") != nullptr ? std::max(1, std::atoi(std::getenv("WWPC_HD_STRESS"))) : 1;
    for (int i = 0; i < s_repeat; ++i) {
        apply();
    }
}
