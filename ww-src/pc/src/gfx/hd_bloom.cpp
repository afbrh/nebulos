// Bloom and color grading (see pc/include/pc/hd_effects.h).
//
// At the end of the 3D scene (after the game's depth of field, before the fade and the 2D), the
// EFB color is resolved and a compute chain builds the bloom at half resolution: a soft-knee
// threshold folded into the first 13-tap downsample (Karis average against fireflies), five more
// 13-tap downsamples, then 3x3 tent upsamples that add each level back (Jimenez, "Next Generation
// Post Processing in Call of Duty: Advanced Warfare", SIGGRAPH 2014). A fullscreen draw then
// writes scene + bloom, graded, over the EFB color; the EFB alpha is left alone.
//
// The EFB holds gamma-encoded 8-bit colors: the threshold works on those values, the blur and the
// addition in linear light.
#include "pc/hd_effects.h"

#include <aurora/gfx.hpp>
#include <dolphin/gx/GXAurora.h>
#include <webgpu/webgpu.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace gfx = aurora::gfx;

namespace {

constexpr uint32_t kLevels = 6;

// --- Shaders ---

const char* const kCommon = R"(
struct Uniforms {
    threshold: f32,  // gamma-space luma where the bloom starts
    knee: f32,       // soft knee half width
    intensity: f32,
    vibrance: f32,
    contrast: f32,
    bloom: u32,
    grading: u32,
    debug_view: u32,
}

fn to_linear(c: vec3f) -> vec3f {
    return pow(max(c, vec3f(0.0)), vec3f(2.2));
}

fn to_gamma(c: vec3f) -> vec3f {
    return pow(max(c, vec3f(0.0)), vec3f(1.0 / 2.2));
}

fn luma(c: vec3f) -> f32 {
    return dot(c, vec3f(0.2126, 0.7152, 0.0722));
}
)";

// 13 taps around uv (texel = source texel size): the five overlapping 2x2 boxes of CoD:AW.
const char* const kDownsample = R"(
@group(0) @binding(0) var source: texture_2d<f32>;
@group(0) @binding(1) var source_sampler: sampler;
@group(0) @binding(2) var destination: texture_storage_2d<rgba16float, write>;
@group(0) @binding(3) var<uniform> uniforms: Uniforms;

fn soft_threshold(c: vec3f) -> vec3f {
    // Luma rather than the max channel: the saturated blue sky and sea must not glow.
    let brightness = luma(c);
    var soft = clamp(brightness - uniforms.threshold + uniforms.knee, 0.0, 2.0 * uniforms.knee);
    soft = soft * soft / (4.0 * uniforms.knee + 1e-4);
    let contribution = max(soft, brightness - uniforms.threshold) / max(brightness, 1e-4);
    // Normalized so that pure white contributes fully whatever the threshold.
    return to_linear(c) * (contribution / max(1.0 - uniforms.threshold, 0.05));
}

fn tap(uv: vec2f) -> vec3f {
    let c = textureSampleLevel(source, source_sampler, uv, 0.0).rgb;
#ifdef PREFILTER
    return soft_threshold(c);
#else
    return c;
#endif
}

fn box_weight(c: vec3f) -> f32 {
#ifdef PREFILTER
    return 1.0 / (1.0 + luma(c));
#else
    return 1.0;
#endif
}

@compute
@workgroup_size(8, 8, 1)
fn main(@builtin(global_invocation_id) global_id: vec3<u32>) {
    let size = textureDimensions(destination);
    if any(global_id.xy >= size) {
        return;
    }
    let uv = (vec2f(global_id.xy) + 0.5) / vec2f(size);
    let t = 1.0 / vec2f(textureDimensions(source));
    let a = tap(uv + t * vec2f(-2.0, -2.0));
    let b = tap(uv + t * vec2f(0.0, -2.0));
    let c = tap(uv + t * vec2f(2.0, -2.0));
    let d = tap(uv + t * vec2f(-1.0, -1.0));
    let e = tap(uv + t * vec2f(1.0, -1.0));
    let f = tap(uv + t * vec2f(-2.0, 0.0));
    let g = tap(uv);
    let h = tap(uv + t * vec2f(2.0, 0.0));
    let i = tap(uv + t * vec2f(-1.0, 1.0));
    let j = tap(uv + t * vec2f(1.0, 1.0));
    let k = tap(uv + t * vec2f(-2.0, 2.0));
    let l = tap(uv + t * vec2f(0.0, 2.0));
    let m = tap(uv + t * vec2f(2.0, 2.0));
    let box0 = (d + e + i + j) * 0.25;
    let box1 = (a + b + f + g) * 0.25;
    let box2 = (b + c + g + h) * 0.25;
    let box3 = (f + g + k + l) * 0.25;
    let box4 = (g + h + l + m) * 0.25;
    let w0 = 0.5 * box_weight(box0);
    let w1 = 0.125 * box_weight(box1);
    let w2 = 0.125 * box_weight(box2);
    let w3 = 0.125 * box_weight(box3);
    let w4 = 0.125 * box_weight(box4);
    let sum = box0 * w0 + box1 * w1 + box2 * w2 + box3 * w3 + box4 * w4;
    textureStore(destination, vec2i(global_id.xy), vec4f(sum / (w0 + w1 + w2 + w3 + w4), 1.0));
}
)";

// destination = base + 3x3 tent of the next (smaller) level.
const char* const kUpsample = R"(
@group(0) @binding(0) var source: texture_2d<f32>;
@group(0) @binding(1) var source_sampler: sampler;
@group(0) @binding(2) var destination: texture_storage_2d<rgba16float, write>;
@group(0) @binding(4) var base: texture_2d<f32>;

fn tap(uv: vec2f) -> vec3f {
    return textureSampleLevel(source, source_sampler, uv, 0.0).rgb;
}

@compute
@workgroup_size(8, 8, 1)
fn main(@builtin(global_invocation_id) global_id: vec3<u32>) {
    let size = textureDimensions(destination);
    if any(global_id.xy >= size) {
        return;
    }
    let uv = (vec2f(global_id.xy) + 0.5) / vec2f(size);
    let t = 1.0 / vec2f(textureDimensions(source));
    var sum = tap(uv) * 4.0;
    sum += (tap(uv + vec2f(-t.x, 0.0)) + tap(uv + vec2f(t.x, 0.0)) + tap(uv + vec2f(0.0, -t.y)) +
            tap(uv + vec2f(0.0, t.y))) * 2.0;
    sum += tap(uv + vec2f(-t.x, -t.y)) + tap(uv + vec2f(t.x, -t.y)) + tap(uv + vec2f(-t.x, t.y)) +
           tap(uv + vec2f(t.x, t.y));
    let below = textureLoad(base, vec2i(global_id.xy), 0).rgb;
    textureStore(destination, vec2i(global_id.xy), vec4f(below + sum / 16.0, 1.0));
}
)";

const char* const kCompositeShader = R"(
@group(0) @binding(0) var scene: texture_2d<f32>;
@group(0) @binding(1) var bloom_sampler: sampler;
@group(0) @binding(2) var bloom: texture_2d<f32>;
@group(0) @binding(3) var<uniform> uniforms: Uniforms;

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

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    let max_coordinates = vec2i(textureDimensions(scene)) - 1i;
    var color = textureLoad(scene, clamp(vec2i(in.position.xy), vec2i(0i), max_coordinates), 0).rgb;
    if uniforms.bloom != 0u {
        let glow = textureSampleLevel(bloom, bloom_sampler, in.uv, 0.0).rgb * (uniforms.intensity / 6.0);
        if uniforms.debug_view != 0u {
            return vec4f(to_gamma(glow), 1.0);
        }
        color = to_gamma(to_linear(color) + glow);
    }
    color = saturate(color);
    if uniforms.grading != 0u {
        // Vibrance: saturation boost weighted toward the less saturated colors.
        let saturation = max(color.r, max(color.g, color.b)) - min(color.r, min(color.g, color.b));
        let y = luma(color);
        color = saturate(mix(vec3f(y), color, 1.0 + uniforms.vibrance * (1.0 - saturation)));
        // Contrast: blend toward a smoothstep S curve (black and white stay put).
        color = mix(color, color * color * (3.0 - 2.0 * color), uniforms.contrast);
    }
    return vec4f(color, 1.0);
}
)";

// --- State ---

// Mirror of the WGSL Uniforms struct.
struct BloomUniforms {
    float threshold;
    float knee;
    float intensity;
    float vibrance;
    float contrast;
    uint32_t bloom;
    uint32_t grading;
    uint32_t debug_view;
};
static_assert(sizeof(BloomUniforms) == 32);

struct ComputePayload {
    WGPUTextureView scene;  // frame-pooled scene color snapshot
    WGPUTextureView down[kLevels];
    WGPUTextureView up[kLevels - 1];
    uint32_t uniformOffset;
    uint32_t uniformSize;
    uint32_t width;  // level 0
    uint32_t height;
};
static_assert(sizeof(ComputePayload) <= gfx::InlineDrawPayloadSize);
static_assert(std::is_trivially_copyable_v<ComputePayload>);

struct CompositePayload {
    WGPUTextureView scene;
    WGPUTextureView bloom;
    uint32_t uniformOffset;
    uint32_t uniformSize;
};
static_assert(sizeof(CompositePayload) <= gfx::InlineDrawPayloadSize);

struct Targets {
    uint32_t width = 0;  // level 0 (half the EFB)
    uint32_t height = 0;
    wgpu::Texture down;
    wgpu::Texture up;
    wgpu::TextureView downMips[kLevels];
    wgpu::TextureView upMips[kLevels - 1];
};

struct Retired {
    Targets targets;
    int framesLeft = 0;
};

struct State {
    bool initialized = false;
    bool failed = false;
    wgpu::Device device;
    wgpu::ComputePipeline prefilter, downsample, upsample;
    WGPUBindGroupLayout prefilterLayout = nullptr, downsampleLayout = nullptr, upsampleLayout = nullptr;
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

// WGSL has no preprocessor: "#ifdef NAME" / "#else" / "#endif" lines are resolved here.
std::string preprocess(const char* body, bool defined) {
    std::string out;
    bool keep = true;
    const char* p = body;
    while (*p != '\0') {
        const char* end = std::strchr(p, '\n');
        const size_t len = end != nullptr ? (size_t)(end - p) : std::strlen(p);
        std::string line(p, len);
        const size_t first = line.find_first_not_of(' ');
        const std::string directive = first == std::string::npos ? std::string() : line.substr(first);
        if (directive.rfind("#ifdef", 0) == 0) {
            keep = defined;
        } else if (directive.rfind("#else", 0) == 0) {
            keep = !keep;
        } else if (directive.rfind("#endif", 0) == 0) {
            keep = true;
        } else if (keep) {
            out += line;
            out += '\n';
        }
        p += len;
        if (*p == '\n') {
            ++p;
        }
    }
    return out;
}

wgpu::ShaderModule make_module(const char* label, const char* body, bool prefilter = false) {
    const std::string source = std::string(kCommon) + preprocess(body, prefilter);
    wgpu::ShaderSourceWGSL wgsl;
    wgsl.code = source.c_str();
    wgpu::ShaderModuleDescriptor desc;
    desc.nextInChain = &wgsl;
    desc.label = label;
    return g.device.CreateShaderModule(&desc);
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
    if (!make_compute("Bloom prefilter", make_module("Bloom prefilter", kDownsample, true), g.prefilter,
                      g.prefilterLayout) ||
        !make_compute("Bloom downsample", make_module("Bloom downsample", kDownsample), g.downsample,
                      g.downsampleLayout) ||
        !make_compute("Bloom upsample", make_module("Bloom upsample", kUpsample), g.upsample, g.upsampleLayout)) {
        std::fprintf(stderr, "[pc] bloom: compute pipelines failed, disabled\n");
        return false;
    }
    wgpu::SamplerDescriptor samplerDesc;
    samplerDesc.label = "Bloom sampler";
    samplerDesc.magFilter = wgpu::FilterMode::Linear;
    samplerDesc.minFilter = wgpu::FilterMode::Linear;
    samplerDesc.addressModeU = wgpu::AddressMode::ClampToEdge;
    samplerDesc.addressModeV = wgpu::AddressMode::ClampToEdge;
    g.sampler = g.device.CreateSampler(&samplerDesc);
    if (!g.sampler) {
        return false;
    }

    gfx::EncoderTaskDescriptor taskDesc;
    taskDesc.label = "Bloom chain";
    taskDesc.callback = encoder_task;
    g.computeTask = gfx::register_encoder_task_type(taskDesc);
    gfx::DrawTypeDescriptor drawDesc;
    drawDesc.label = "Bloom composite";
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
    auto create = [&](const char* label, uint32_t mips) {
        wgpu::TextureDescriptor desc;
        desc.label = label;
        desc.usage = wgpu::TextureUsage::StorageBinding | wgpu::TextureUsage::TextureBinding;
        desc.size = {width, height, 1};
        desc.format = wgpu::TextureFormat::RGBA16Float;
        desc.mipLevelCount = mips;
        return g.device.CreateTexture(&desc);
    };
    Targets t;
    t.down = create("Bloom downsample chain", kLevels);
    t.up = create("Bloom upsample chain", kLevels - 1);
    if (!t.down || !t.up) {
        return false;
    }
    for (uint32_t mip = 0; mip < kLevels; ++mip) {
        wgpu::TextureViewDescriptor viewDesc;
        viewDesc.baseMipLevel = mip;
        viewDesc.mipLevelCount = 1;
        t.downMips[mip] = t.down.CreateView(&viewDesc);
        if (mip < kLevels - 1) {
            t.upMips[mip] = t.up.CreateView(&viewDesc);
        }
    }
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

// Render worker: the bloom chain, between two EFB passes.
void encoder_task(const gfx::EncoderTaskContext& ctx, const wgpu::CommandEncoder& cmd, const void* payload,
                  size_t payloadSize, void*) {
    if (payloadSize != sizeof(ComputePayload)) {
        return;
    }
    ComputePayload d;
    std::memcpy(&d, payload, sizeof(d));
    const auto& u = ctx.uniformBuffer;
    // Downsamples 0..5, then upsamples 4..0 (the first reads the last downsample).
    WGPUBindGroup groups[kLevels * 2 - 1] = {};
    for (uint32_t i = 0; i < kLevels; ++i) {
        // Only the prefilter reads the uniforms (auto layouts leave unused bindings out).
        groups[i] = i == 0 ? make_bind_group(ctx.device, g.prefilterLayout,
                                             {texture_entry(0, d.scene), sampler_entry(1), texture_entry(2, d.down[0]),
                                              uniform_entry(3, u, d.uniformOffset, d.uniformSize)})
                           : make_bind_group(ctx.device, g.downsampleLayout,
                                             {texture_entry(0, d.down[i - 1]), sampler_entry(1),
                                              texture_entry(2, d.down[i])});
    }
    for (uint32_t i = 0; i < kLevels - 1; ++i) {
        const uint32_t level = kLevels - 2 - i;
        groups[kLevels + i] = make_bind_group(
            ctx.device, g.upsampleLayout,
            {texture_entry(0, level == kLevels - 2 ? d.down[kLevels - 1] : d.up[level + 1]), sampler_entry(1),
             texture_entry(2, d.up[level]), texture_entry(4, d.down[level])});
    }
    bool ok = true;
    for (WGPUBindGroup group : groups) {
        ok = ok && group != nullptr;
    }
    if (ok) {
        wgpu::ComputePassDescriptor passDesc;
        passDesc.label = "Bloom chain";
        wgpu::ComputePassEncoder pass = cmd.BeginComputePass(&passDesc);
        WGPUComputePassEncoder p = pass.Get();
        for (uint32_t i = 0; i < kLevels * 2 - 1; ++i) {
            const uint32_t level = i < kLevels ? i : kLevels * 2 - 2 - i;
            pass.SetPipeline(i == 0 ? g.prefilter : i < kLevels ? g.downsample : g.upsample);
            wgpuComputePassEncoderSetBindGroup(p, 0, groups[i], 0, nullptr);
            const uint32_t w = std::max(d.width >> level, 1u);
            const uint32_t h = std::max(d.height >> level, 1u);
            pass.DispatchWorkgroups(div_ceil(w, 8), div_ceil(h, 8), 1);
        }
        pass.End();
    }
    for (WGPUBindGroup group : groups) {
        if (group != nullptr) {
            wgpuBindGroupRelease(group);
        }
    }
}

bool make_composite(const gfx::RenderTargetLayout& layout) {
    const auto module = make_module("Bloom composite", kCompositeShader);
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
    desc.label = "Bloom composite";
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

// Render worker: inside the EFB pass that follows the bloom chain.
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
                                          {texture_entry(0, d.scene), sampler_entry(1), texture_entry(2, d.bloom),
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

}  // namespace

void pc_hd_bloom_apply() {
    for (auto it = g.retired.begin(); it != g.retired.end();) {
        it = --it->framesLeft <= 0 ? g.retired.erase(it) : it + 1;
    }
    const PcBloomOptions opt = pc_display_bloom_options();
    const bool bloom = opt.bloom && opt.intensity > 0.0f;
    const bool grading = opt.grading && (opt.vibrance != 0.0f || opt.contrast != 0.0f);
    if ((!bloom && !grading) || g.failed) {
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
        std::fprintf(stderr, "[pc] bloom: no color snapshot, disabled\n");
        g.failed = true;
        return;
    }
    // Half of the window's resolution, whatever the render scale.
    const float divisor = 2.0f * pc_display_render_scale();
    const uint32_t width = (uint32_t)((float)resolved.width / divisor);
    const uint32_t height = (uint32_t)((float)resolved.height / divisor);
    if (width < (2u << kLevels) || height < (2u << kLevels) || !ensure_targets(width, height)) {
        return;
    }

    BloomUniforms u{};
    u.threshold = std::clamp(opt.threshold, 0.0f, 0.95f);
    u.knee = std::max(u.threshold * 0.5f, 1e-3f);
    u.intensity = opt.intensity;
    u.vibrance = opt.vibrance;
    u.contrast = opt.contrast;
    u.bloom = bloom ? 1u : 0u;
    u.grading = grading ? 1u : 0u;
    u.debug_view = opt.debug ? 1u : 0u;
    const gfx::Range range = gfx::push_uniform(reinterpret_cast<const uint8_t*>(&u), sizeof(u));
    if (range.size == 0) {
        return;
    }

    if (bloom) {
        ComputePayload cp{};
        cp.scene = resolved.color.Get();
        for (uint32_t i = 0; i < kLevels; ++i) {
            cp.down[i] = g.targets.downMips[i].Get();
            if (i < kLevels - 1) {
                cp.up[i] = g.targets.upMips[i].Get();
            }
        }
        cp.uniformOffset = range.offset;
        cp.uniformSize = range.size;
        cp.width = width;
        cp.height = height;
        if (!gfx::push_encoder_task(g.computeTask, &cp, sizeof(cp))) {
            return;
        }
    }
    const CompositePayload dp{resolved.color.Get(), g.targets.upMips[0].Get(), range.offset, range.size};
    gfx::push_custom_draw(g.drawType, &dp, sizeof(dp));
}
