// Sun shafts / god rays and light halos (see pc/include/pc/hd_effects.h).
//
// Sun: screen-space light scattering (Mitchell, "Volumetric Light Scattering as a Post-Process",
// GPU Gems 3, ch. 13), run in two radial passes as in Crytek's version so a few samples per pass
// cover the whole ray without banding. At the end of the 3D scene the EFB color and depth are
// resolved and a compute chain runs:
//   0. occlusion: one 64-tap disc of depth around the sun (and around each light below) gives the
//      fraction of it that is visible, smoothed over time (~0.25 s) in a small persistent buffer so
//      a sun or a torch going behind a tower or a character fades instead of popping;
//   1. emission (half resolution): only the brightest sky pixels (cleared depth, reversed Z) emit,
//      weighted by their distance to the sun on screen, so the sun disc, its halo and the sunlit
//      cloud rims emit and the terrain, characters and shaded cloud sides occlude;
//   2. a long radial blur toward the sun (decaying along the ray, jittered);
//   3. a short radial blur over the result, which fills the gaps between the first pass' samples.
// A fullscreen draw then adds the warm-tinted rays (scaled by the smoothed sun visibility) and the
// light halos to the scene in linear light (EFB alpha kept).
//
// The sun is the game's own (dKankyo_sun_Packet, placed by dKyr_sun_move at eye + 8000 * the sun
// direction, as drawn and as used for the lens flare); the rays fade with the sun's alpha (day
// only), the time of day, bad weather, and as the sun leaves the screen. Stages without a sky
// (interiors, dungeons) never create the sun packet, so no rays there.
//
// Light halos: the point lights actors register with dKy_plight_set (torches and braziers, Windfall's
// street lamps, lanterns, fires...; not the stage's invisible fill lights) get a small soft halo
// with a faint starburst, in the light's color, depth-occluded the same way, stronger at night.
#include "pc/hd_effects.h"

#include "d/d_com_inf_game.h"
#include "d/d_camera.h"
#include "m_Do/m_Do_machine.h"
#include "d/d_kankyo.h"
#include "d/d_kankyo_wether.h"
#include "d/d_stage.h"
#include "f_op/f_op_camera.h"
#include "f_op/f_op_view.h"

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

constexpr int kMaxLights = 16;
constexpr int kVisSlots = kMaxLights + 1;  // slot 0: the sun

// --- Shaders ---

const char* const kCommon = R"(
struct Light {
    pos: vec4f,    // xy: uv, z: halo radius (fraction of the screen height), w: depth of the light (reversed Z)
    color: vec4f,  // rgb: linear color * intensity (0 = unused slot), w: 1 = new light in this slot (fades in from 0)
}

struct Uniforms {
    tint: vec4f,     // rgb: ray color (linear), a: ray intensity (0 = no sun this frame)
    sun: vec4f,      // xy: sun position (uv, may be off screen), z: aspect (w / h), w: emission falloff
    params: vec4f,   // x: ray length (fraction of the way to the sun), y: decay per sample (long pass)
    timing: vec4f,   // x: sun smoothing weight this frame, y: sun disc radius (screen height),
                     // z: light smoothing weight this frame, w: cap on the light added (linear)
    flags: vec4u,    // x: debug view, y: 1 = the sun just appeared (fades in from 0)
    lights: array<Light, 16>,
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

// One workgroup per slot: workgroup 0 is the sun, workgroup i the light i - 1.
const char* const kOcclusionShader = R"(
@group(0) @binding(0) var depth: texture_2d<f32>;
@group(0) @binding(1) var<storage, read_write> visibility: array<f32>;
@group(0) @binding(2) var<uniform> uniforms: Uniforms;

var<workgroup> taps: array<f32, 64>;

@compute
@workgroup_size(64, 1, 1)
fn main(@builtin(workgroup_id) group_id: vec3<u32>, @builtin(local_invocation_index) index: u32) {
    let slot = group_id.x;
    var center = uniforms.sun.xy;
    var radius = uniforms.timing.y;
    var reference = 0.0;
    var reset = uniforms.flags.y != 0u;
    var is_active = uniforms.tint.a > 0.0;
    if slot > 0u {
        let light = uniforms.lights[slot - 1u];
        center = light.pos.xy;
        radius = light.pos.z * 0.35;
        reference = light.pos.w;
        reset = light.color.w > 0.5;
        is_active = any(light.color.rgb > vec3f(0.0));
    }
    // Vogel disc.
    let r = sqrt((f32(index) + 0.5) / 64.0) * radius;
    let theta = f32(index) * 2.3999632;
    let uv = center + vec2f(cos(theta) * r / uniforms.sun.z, sin(theta) * r);
    var visible = 0.0;
    if all(uv >= vec2f(0.0)) && all(uv <= vec2f(1.0)) {
        let size = vec2i(textureDimensions(depth));
        let d = textureLoad(depth, clamp(vec2i(uv * vec2f(size)), vec2i(0i), size - 1i), 0i).r;
        // Sun: the sky (cleared depth). Lights: nothing nearer than the light (reversed Z).
        visible = select(select(0.0, 1.0, d <= reference), select(0.0, 1.0, d <= 1e-7), slot == 0u);
    } else if slot == 0u {
        visible = 1.0;  // off screen: the screen-edge fade takes over
    }
    taps[index] = visible;
    workgroupBarrier();
    if index == 0u {
        var sum = 0.0;
        for (var i = 0u; i < 64u; i++) {
            sum += taps[i];
        }
        let target_value = select(0.0, sum / 64.0, is_active);
        // Anything but a sane 0..1 value left in the buffer (never written, NaN) restarts from 0.
        let stored = visibility[slot];
        let previous = select(select(0.0, stored, stored >= 0.0 && stored <= 1.0), 0.0, reset);
        // Lights fade in more slowly than the sun: a short flash (a hit spark) never gets a halo.
        let weight = select(uniforms.timing.x, uniforms.timing.z, slot > 0u);
        let next = mix(previous, target_value, weight);
        visibility[slot] = select(0.0, next, next >= 0.0 && next <= 1.0);
    }
}
)";

const char* const kEmissionShader = R"(
@group(0) @binding(0) var scene: texture_2d<f32>;
@group(0) @binding(1) var linear_sampler: sampler;
@group(0) @binding(2) var depth: texture_2d<f32>;
@group(0) @binding(3) var destination: texture_storage_2d<rgba16float, write>;
@group(0) @binding(4) var<uniform> uniforms: Uniforms;

fn is_sky(p: vec2i, size: vec2i) -> f32 {
    // Reversed Z: the sky is where the depth stayed cleared (0).
    let d = textureLoad(depth, clamp(p, vec2i(0i), size - 1i), 0i).r;
    return select(0.0, 1.0, d <= 1e-7);
}

@compute
@workgroup_size(8, 8, 1)
fn main(@builtin(global_invocation_id) global_id: vec3<u32>) {
    let size = textureDimensions(destination);
    if any(global_id.xy >= size) {
        return;
    }
    let uv = (vec2f(global_id.xy) + 0.5) / vec2f(size);
    let depth_size = vec2i(textureDimensions(depth));
    let p = vec2i(uv * vec2f(depth_size) - 0.5);
    let sky = (is_sky(p, depth_size) + is_sky(p + vec2i(1i, 0i), depth_size) +
               is_sky(p + vec2i(0i, 1i), depth_size) + is_sky(p + vec2i(1i, 1i), depth_size)) * 0.25;
    if sky <= 0.0 {
        textureStore(destination, vec2i(global_id.xy), vec4f(0.0, 0.0, 0.0, 1.0));
        return;
    }
    let gamma_color = textureSampleLevel(scene, linear_sampler, uv, 0.0).rgb;
    let color = to_linear(gamma_color);
    // Only the brightest sky emits (the sun disc, its halo, sunlit cloud rims): the plain sky and the
    // clouds' shaded sides then occlude like the terrain does, which is what draws the shafts.
    let b = smoothstep(0.62, 0.98, luma(gamma_color));
    let brightness = b * b;
    let offset = (uv - uniforms.sun.xy) * vec2f(uniforms.sun.z, 1.0);
    let falloff = exp(-min(dot(offset, offset) * uniforms.sun.w, 60.0));
    let emitted = color * (sky * brightness * falloff);
    // Never more than a white sky pixel, never NaN.
    let safe = select(vec3f(0.0), min(emitted, vec3f(1.0)), emitted >= vec3f(0.0));
    textureStore(destination, vec2i(global_id.xy), vec4f(safe, 1.0));
}
)";

// Radial blur toward the sun. LONG: the whole way (jittered, decaying); else a 16th of it.
const char* const kRadialShader = R"(
@group(0) @binding(0) var source: texture_2d<f32>;
@group(0) @binding(1) var linear_sampler: sampler;
@group(0) @binding(2) var destination: texture_storage_2d<rgba16float, write>;
@group(0) @binding(3) var<uniform> uniforms: Uniforms;

#ifdef LONG
const SAMPLES: i32 = 32;
#else
const SAMPLES: i32 = 16;
#endif

// The way to the sun, at most one screen height long: with the sun far off screen the rays stay
// short instead of smearing whole wedges across the picture.
fn to_sun(uv: vec2f) -> vec2f {
    let v = uniforms.sun.xy - uv;
    let len = length(v * vec2f(uniforms.sun.z, 1.0));
    return v * min(1.0, 1.0 / max(len, 1e-4));
}

// Jimenez' interleaved gradient noise.
fn noise(p: vec2f) -> f32 {
    return fract(52.9829189 * fract(dot(p, vec2f(0.06711056, 0.00583715))));
}

@compute
@workgroup_size(8, 8, 1)
fn main(@builtin(global_invocation_id) global_id: vec3<u32>) {
    let size = textureDimensions(destination);
    if any(global_id.xy >= size) {
        return;
    }
    let uv = (vec2f(global_id.xy) + 0.5) / vec2f(size);
#ifdef LONG
    let delta = to_sun(uv) * (uniforms.params.x / f32(SAMPLES));
    let decay = uniforms.params.y;
    var pos = uv + delta * noise(vec2f(global_id.xy));
#else
    let delta = to_sun(uv) * (uniforms.params.x / f32(SAMPLES * 16));
    let decay = 1.0;
    var pos = uv;
#endif
    var sum = vec3f(0.0);
    var total = 0.0;
    var weight = 1.0;
    for (var i = 0i; i < SAMPLES; i++) {
        // Off-screen samples count as dark: the rays fade out at the screen edges.
        if all(pos >= vec2f(0.0)) && all(pos <= vec2f(1.0)) {
            sum += textureSampleLevel(source, linear_sampler, pos, 0.0).rgb * weight;
        }
        total += weight;
        weight *= decay;
        pos += delta;
    }
    let average = sum / max(total, 1e-4);
    textureStore(destination, vec2i(global_id.xy),
                 vec4f(select(vec3f(0.0), min(average, vec3f(1.0)), average >= vec3f(0.0)), 1.0));
}
)";

const char* const kCompositeShader = R"(
@group(0) @binding(0) var scene: texture_2d<f32>;
@group(0) @binding(1) var linear_sampler: sampler;
@group(0) @binding(2) var rays: texture_2d<f32>;
@group(0) @binding(3) var<uniform> uniforms: Uniforms;
@group(0) @binding(4) var<storage, read> visibility: array<f32>;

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
    let color = textureLoad(scene, clamp(vec2i(in.position.xy), vec2i(0i), max_coordinates), 0).rgb;
    var light = vec3f(0.0);
    if uniforms.tint.a > 0.0 {
        // A sun mostly hidden behind a tower or a cloud still leaks shafts around it, but dimmer.
        let v0 = visibility[0];
        let sun_visibility = mix(0.45, 1.0, select(0.0, v0, v0 >= 0.0 && v0 <= 1.0));
        let from_sun = (in.uv - uniforms.sun.xy) * vec2f(uniforms.sun.z, 1.0);
        let reach = exp(-min(dot(from_sun, from_sun) * 0.9, 60.0));
        let sampled = textureSampleLevel(rays, linear_sampler, in.uv, 0.0).rgb;
        let ray = select(vec3f(0.0), min(sampled, vec3f(1.0)), sampled >= vec3f(0.0));
        var shafts = ray * uniforms.tint.rgb * (uniforms.tint.a * sun_visibility * reach);
        // Soft shoulder: strong shafts saturate smoothly instead of washing whole areas out flat.
        shafts = shafts / (vec3f(1.0) + shafts * 0.8);
        light = shafts;
    }
    for (var i = 0u; i < 16u; i++) {
        let l = uniforms.lights[i];
        let stored = visibility[i + 1u];
        let v = select(0.0, stored, stored >= 0.0 && stored <= 1.0);
        if v <= 0.002 || all(l.color.rgb <= vec3f(0.0)) || !(l.pos.z > 0.0) {
            continue;
        }
        let d = (in.uv - l.pos.xy) * vec2f(uniforms.sun.z, 1.0);
        let q = length(d) / l.pos.z;
        if q > 4.0 {
            continue;
        }
        // Soft core, wide faint scattering and a subtle six-pointed starburst.
        let core = exp(-q * q * 6.0);
        let halo = exp(-q * 1.8) * 0.3;
        let angle = atan2(d.y, d.x);
        let star = pow(abs(cos(angle * 3.0)), 40.0) * exp(-q * 1.2) * 0.25;
        // Each light adds at most a half-bright glow, whatever the game set its color to.
        light += min(l.color.rgb * (v * (core * 0.6 + halo + star) * (1.0 - smoothstep(3.0, 4.0, q))),
                     vec3f(0.5));
    }
    // Hard cap on everything added (timing.w), so nothing can ever wash the picture out to white
    // (and a NaN from anywhere adds nothing).
    light = select(vec3f(0.0), min(light, vec3f(uniforms.timing.w)), light >= vec3f(0.0));
    if uniforms.flags.x == 1u {
        return vec4f(to_gamma(light), 1.0);
    }
    if uniforms.flags.x == 2u {
        light *= 6.0;  // debug: exaggerated over the scene
    }
    // Added in linear light, with a soft shoulder so the sky near the sun does not clip flat.
    let lit = to_linear(color);
    let sum = lit + light * (vec3f(1.0) - lit * 0.5);
    return vec4f(saturate(to_gamma(sum)), 1.0);
}
)";

// --- State ---

// Mirror of the WGSL structs.
struct LightUniform {
    float pos[4];
    float color[4];
};
struct RayUniforms {
    float tint[4];
    float sun[4];
    float params[4];
    float timing[4];
    uint32_t flags[4];
    LightUniform lights[kMaxLights];
};
static_assert(sizeof(RayUniforms) == 80 + 32 * kMaxLights);

struct ComputePayload {
    WGPUTextureView scene;
    WGPUTextureView depth;
    WGPUTextureView emission;
    WGPUTextureView longPass;
    WGPUTextureView shortPass;
    uint32_t uniformOffset;
    uint32_t uniformSize;
    uint32_t width;
    uint32_t height;
    uint32_t rays;  // 0: occlusion only (no sun this frame)
};
static_assert(sizeof(ComputePayload) <= gfx::InlineDrawPayloadSize);
static_assert(std::is_trivially_copyable_v<ComputePayload>);

struct CompositePayload {
    WGPUTextureView scene;
    WGPUTextureView rays;
    uint32_t uniformOffset;
    uint32_t uniformSize;
    float trim;  // cutscene black bars: height of each one, fraction of the picture height
};
static_assert(sizeof(CompositePayload) <= gfx::InlineDrawPayloadSize);

struct Targets {
    uint32_t width = 0;
    uint32_t height = 0;
    wgpu::Texture emission, longPass, shortPass;
    wgpu::TextureView emissionView, longView, shortView;
};

struct Retired {
    Targets targets;
    int framesLeft = 0;
};

struct State {
    bool initialized = false;
    bool failed = false;
    wgpu::Device device;
    wgpu::ComputePipeline occlusion, emission, radialLong, radialShort;
    WGPUBindGroupLayout occlusionLayout = nullptr, emissionLayout = nullptr, longLayout = nullptr,
                        shortLayout = nullptr;
    wgpu::Sampler sampler;
    wgpu::Buffer visibility;  // kVisSlots floats, persistent (GPU side only)
    gfx::EncoderTaskId computeTask = gfx::InvalidEncoderTask;
    gfx::DrawTypeId drawType = gfx::InvalidDrawType;
    Targets targets;
    std::vector<Retired> retired;
    // Game thread.
    float fade = 0.0f;  // smoothed sun presence (time of day, weather)
    bool sunWasActive = false;
    const void* slotKeys[kMaxLights] = {};  // the LIGHT_INFLUENCE in each light slot last frame
    std::chrono::steady_clock::time_point last;
    bool haveLast = false;
    // Game thread: camera of the previous frame, to tell camera cuts and zoom changes.
    bool haveCamera = false;
    float lastEye[3] = {};
    float lastForward[3] = {};
    float lastFovy = 0.0f;
    uint32_t lastFrame = 0;
    int slotAge[kMaxLights] = {};  // frames each light slot has held its light
    // Render worker only.
    bool chainOk = false;  // this frame's compute chain ran (else the composite draws nothing)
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

wgpu::ShaderModule make_module(const char* label, const char* body, bool defined = false) {
    const std::string source = std::string(kCommon) + preprocess(body, defined);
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
    if (!make_compute("Light occlusion", make_module("Light occlusion", kOcclusionShader), g.occlusion,
                      g.occlusionLayout) ||
        !make_compute("Sun rays emission", make_module("Sun rays emission", kEmissionShader), g.emission,
                      g.emissionLayout) ||
        !make_compute("Sun rays long", make_module("Sun rays long", kRadialShader, true), g.radialLong,
                      g.longLayout) ||
        !make_compute("Sun rays short", make_module("Sun rays short", kRadialShader, false), g.radialShort,
                      g.shortLayout)) {
        std::fprintf(stderr, "[pc] sun rays: compute pipelines failed, disabled\n");
        return false;
    }
    wgpu::SamplerDescriptor samplerDesc;
    samplerDesc.label = "Sun rays sampler";
    samplerDesc.magFilter = wgpu::FilterMode::Linear;
    samplerDesc.minFilter = wgpu::FilterMode::Linear;
    samplerDesc.addressModeU = wgpu::AddressMode::ClampToEdge;
    samplerDesc.addressModeV = wgpu::AddressMode::ClampToEdge;
    g.sampler = g.device.CreateSampler(&samplerDesc);
    wgpu::BufferDescriptor bufferDesc;
    bufferDesc.label = "Light visibility";
    bufferDesc.usage = wgpu::BufferUsage::Storage;
    bufferDesc.size = 128;
    g.visibility = g.device.CreateBuffer(&bufferDesc);  // zero-initialized
    if (!g.sampler || !g.visibility) {
        return false;
    }
    gfx::EncoderTaskDescriptor taskDesc;
    taskDesc.label = "Sun rays chain";
    taskDesc.callback = encoder_task;
    g.computeTask = gfx::register_encoder_task_type(taskDesc);
    gfx::DrawTypeDescriptor drawDesc;
    drawDesc.label = "Sun rays composite";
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
    t.emission = create("Sun rays emission");
    t.longPass = create("Sun rays long pass");
    t.shortPass = create("Sun rays short pass");
    if (!t.emission || !t.longPass || !t.shortPass) {
        return false;
    }
    t.emissionView = t.emission.CreateView();
    t.longView = t.longPass.CreateView();
    t.shortView = t.shortPass.CreateView();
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

WGPUBindGroupEntry visibility_entry(uint32_t binding) {
    return buffer_entry(binding, g.visibility, 0, kVisSlots * sizeof(float));
}

WGPUBindGroup make_bind_group(const wgpu::Device& device, WGPUBindGroupLayout layout,
                              std::initializer_list<WGPUBindGroupEntry> entries) {
    WGPUBindGroupDescriptor desc = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    desc.layout = layout;
    desc.entryCount = entries.size();
    desc.entries = entries.begin();
    return wgpuDeviceCreateBindGroup(device.Get(), &desc);
}

// Render worker: the occlusion and ray chain, between two EFB passes.
void encoder_task(const gfx::EncoderTaskContext& ctx, const wgpu::CommandEncoder& cmd, const void* payload,
                  size_t payloadSize, void*) {
    if (payloadSize != sizeof(ComputePayload)) {
        return;
    }
    ComputePayload d;
    std::memcpy(&d, payload, sizeof(d));
    const auto& u = ctx.uniformBuffer;
    WGPUBindGroup groups[4] = {
        make_bind_group(ctx.device, g.occlusionLayout,
                        {texture_entry(0, d.depth), visibility_entry(1),
                         buffer_entry(2, u, d.uniformOffset, d.uniformSize)}),
        nullptr,
        nullptr,
        nullptr,
    };
    if (d.rays != 0) {
        groups[1] = make_bind_group(ctx.device, g.emissionLayout,
                                    {texture_entry(0, d.scene), sampler_entry(1), texture_entry(2, d.depth),
                                     texture_entry(3, d.emission), buffer_entry(4, u, d.uniformOffset, d.uniformSize)});
        groups[2] = make_bind_group(ctx.device, g.longLayout,
                                    {texture_entry(0, d.emission), sampler_entry(1), texture_entry(2, d.longPass),
                                     buffer_entry(3, u, d.uniformOffset, d.uniformSize)});
        groups[3] = make_bind_group(ctx.device, g.shortLayout,
                                    {texture_entry(0, d.longPass), sampler_entry(1), texture_entry(2, d.shortPass),
                                     buffer_entry(3, u, d.uniformOffset, d.uniformSize)});
    }
    const bool ok = groups[0] != nullptr && (d.rays == 0 || (groups[1] && groups[2] && groups[3]));
    // Without this frame's chain, the composite would show a previous frame's rays (another
    // camera, another sun position): it draws nothing instead.
    g.chainOk = ok;
    if (ok) {
        wgpu::ComputePassDescriptor passDesc;
        passDesc.label = "Sun rays chain";
        wgpu::ComputePassEncoder pass = cmd.BeginComputePass(&passDesc);
        WGPUComputePassEncoder p = pass.Get();
        pass.SetPipeline(g.occlusion);
        wgpuComputePassEncoderSetBindGroup(p, 0, groups[0], 0, nullptr);
        pass.DispatchWorkgroups(kVisSlots, 1, 1);
        if (d.rays != 0) {
            const wgpu::ComputePipeline* pipelines[3] = {&g.emission, &g.radialLong, &g.radialShort};
            for (int i = 0; i < 3; ++i) {
                pass.SetPipeline(*pipelines[i]);
                wgpuComputePassEncoderSetBindGroup(p, 0, groups[i + 1], 0, nullptr);
                pass.DispatchWorkgroups(div_ceil(d.width, 8), div_ceil(d.height, 8), 1);
            }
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
    const auto module = make_module("Sun rays composite", kCompositeShader);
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
    desc.label = "Sun rays composite";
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

// Render worker: inside the EFB pass that follows the ray chain.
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
                                          {texture_entry(0, d.scene), sampler_entry(1), texture_entry(2, d.rays),
                                           buffer_entry(3, ctx.uniformBuffer, d.uniformOffset, d.uniformSize),
                                           visibility_entry(4)});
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

// How much sun there is this frame (0..1), before the on-screen fade: day, clear weather, a sky.
float sun_presence() {
    dScnKy_env_light_c& env = dKy_getEnvlight();
    if (!env.mbSunInitialized || env.mpSunPacket == nullptr || env.mbVrboxInvisible) {
        return 0.0f;
    }
    stage_stag_info_class* stag = dComIfGp_getStageStagInfo();
    if (stag == nullptr || dStage_stagInfo_GetSTType(stag) == dStageType_MISC_e) {
        return 0.0f;
    }
    // Time of day 0..360 (15 per hour): rays from 7:00 (dawn glow) to 19:00, fading in and out
    // over the hour where dKyr_sun_move fades the sun disc itself.
    const float time = env.mCurTime;
    float presence = smoothstep(97.5f, 120.0f, time) * (1.0f - smoothstep(270.0f, 292.5f, time));
    // Rain, storms, fog palettes: no sun.
    if (env.mColpatWeather != 0) {
        presence = 0.0f;
    } else if (env.mColpatCurr != 0) {
        presence *= 1.0f - std::clamp(env.mColPatBlend, 0.0f, 1.0f);
    }
    return presence * std::clamp(env.mpSunPacket->mSunAlpha, 0.0f, 1.0f);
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

struct Projection {
    const view_class* view;
    // GX projection (clip w = -z_view); false when the point is behind the camera.
    bool to_screen(const float vs[3], float& u, float& v) const {
        const auto& p = view->mProjMtx;
        const float w = -vs[2];
        if (w < 1e-3f) {
            return false;
        }
        u = (p[0][0] * vs[0] + p[0][2] * vs[2]) / w * 0.5f + 0.5f;
        v = 0.5f - (p[1][1] * vs[1] + p[1][2] * vs[2]) / w * 0.5f;
        return true;
    }
    // Reversed-Z WebGPU depth of a view-space z (GX clip z in [-w, 0] -> [0, w], reversed).
    float depth(float zv) const {
        const auto& p = view->mProjMtx;
        return (p[2][2] * zv + p[2][3]) / zv;
    }
};

struct Candidate {
    const LIGHT_INFLUENCE* key;
    float distance;
    LightUniform u;
};

// The on-screen actor point lights, nearest first, at most kMaxLights.
int gather_lights(const view_class* view, float aspect, float intensity, Candidate* out) {
    dScnKy_env_light_c& env = dKy_getEnvlight();
    const LIGHT_INFLUENCE* stageBegin = &env.mLightInfluence[0];
    const LIGHT_INFLUENCE* stageEnd = stageBegin + 30;
    const Projection proj{view};
    const auto& m = view->mViewMtx;
    const float yScale = view->mProjMtx[1][1];
    std::vector<Candidate> found;
    for (LIGHT_INFLUENCE* light : env.mpPLights) {
        // Stage lights (dKy_setLight_init) are invisible fill lights placed in the rooms.
        if (light == nullptr || (light >= stageBegin && light < stageEnd) || !(light->mPower > 0.0f) ||
            !(light->mPower < 100000.0f)) {
            continue;
        }
        // (Torches and fires drive their color past 255 to light the models brightly: the halo only
        // takes the hue, normalized below. One-frame effect lights are filtered by the persistence
        // test, sword sparks included.)
        if (!std::isfinite(light->mPos.x) || !std::isfinite(light->mPos.y) || !std::isfinite(light->mPos.z)) {
            continue;
        }
        const float r = std::clamp((float)light->mColor.r, 0.0f, 2000.0f) / 255.0f;
        const float gr = std::clamp((float)light->mColor.g, 0.0f, 2000.0f) / 255.0f;
        const float b = std::clamp((float)light->mColor.b, 0.0f, 2000.0f) / 255.0f;
        const float peak = std::max(r, std::max(gr, b));
        if (peak < 0.15f) {
            continue;  // off or nearly black (fading out)
        }
        // The flame sits a little above the light's position (a torch's bowl, a lamp's wick).
        const cXyz pos(light->mPos.x, light->mPos.y + 20.0f, light->mPos.z);
        float vs[3];
        for (int i = 0; i < 3; ++i) {
            vs[i] = m[i][0] * pos.x + m[i][1] * pos.y + m[i][2] * pos.z + m[i][3];
        }
        const float distance = -vs[2];
        if (distance < 60.0f || distance > 12000.0f) {
            continue;
        }
        float u, v;
        if (!proj.to_screen(vs, u, v) || !std::isfinite(u) || !std::isfinite(v) || u < -0.05f || u > 1.05f ||
            v < -0.05f || v > 1.05f) {
            continue;
        }
        Candidate c{};
        c.key = light;
        c.distance = distance;
        // A ~60-unit halo in the world (a torch flame is ~30), never tiny far away.
        c.u.pos[0] = u;
        c.u.pos[1] = v;
        c.u.pos[2] = std::clamp(60.0f * yScale / distance * 0.5f, 0.008f, 0.14f);
        // Occluded by anything nearer than the flame, pulled a bit toward the camera (the lamp's
        // own glass and the torch's bowl).
        const float pull = std::min(35.0f, distance * 0.5f);
        c.u.pos[3] = std::clamp(proj.depth(vs[2] + pull), 0.0f, 1.0f);
        // Linear color, normalized to its brightest channel: the halo shows the hue, not the power.
        const float lin[3] = {std::pow(r / peak, 2.2f), std::pow(gr / peak, 2.2f), std::pow(b / peak, 2.2f)};
        // Fade out far away.
        const float fade = 1.0f - smoothstep(6000.0f, 12000.0f, distance);
        for (int i = 0; i < 3; ++i) {
            c.u.color[i] = lin[i] * intensity * fade;
        }
        (void)aspect;
        found.push_back(c);
    }
    std::sort(found.begin(), found.end(), [](const Candidate& a, const Candidate& b) { return a.distance < b.distance; });
    const int count = std::min((int)found.size(), kMaxLights);
    std::copy(found.begin(), found.begin() + count, out);
    return count;
}

}  // namespace

namespace {
void apply(const view_class* view) {
    for (auto it = g.retired.begin(); it != g.retired.end();) {
        it = --it->framesLeft <= 0 ? g.retired.erase(it) : it + 1;
    }
    const auto now = std::chrono::steady_clock::now();
    const float dt = g.haveLast ? std::clamp(std::chrono::duration<float>(now - g.last).count(), 0.0f, 0.25f) : 0.0f;
    g.last = now;
    g.haveLast = true;

    const PcGodRaysOptions opt = pc_display_godrays_options();
    const bool raysOn = opt.enabled && opt.intensity > 0.0f;
    const bool halosOn = opt.halos && opt.halosIntensity > 0.0f;
    // Forget the smoothed visibilities (the sun and every light fade in again from zero).
    auto reset_temporal = [] {
        g.sunWasActive = false;
        std::fill(std::begin(g.slotKeys), std::end(g.slotKeys), nullptr);
        std::fill(std::begin(g.slotAge), std::end(g.slotAge), 0);
    };
    if ((!raysOn && !halosOn) || g.failed || view == nullptr || ab_off()) {
        g.fade = 0.0f;
        g.haveCamera = false;
        reset_temporal();
        return;
    }
    const auto& p = view->mProjMtx;
    if (p[3][2] != -1.0f || p[0][0] == 0.0f || p[1][1] == 0.0f || p[2][3] == 0.0f) {
        g.haveCamera = false;
        reset_temporal();
        return;  // not a perspective projection
    }
    // Garbage matrices (a camera being set up, a broken cutscene) never reach the GPU.
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (!std::isfinite(p[r][c]) || (r < 3 && !std::isfinite(view->mViewMtx[r][c]))) {
                g.haveCamera = false;
                reset_temporal();
                return;
            }
        }
    }
    const Projection proj{view};

    // Camera cuts, zoom changes (telescope, first person, cutscene cameras) and frames where the
    // effect did not run (menus, loading, another pass): what was smoothed over the previous
    // frames belongs to another picture, start over.
    {
        const auto& vm = view->mViewMtx;
        const float eye[3] = {view->mLookat.mEye.x, view->mLookat.mEye.y, view->mLookat.mEye.z};
        const float forward[3] = {vm[2][0], vm[2][1], vm[2][2]};
        const uint32_t frame = gfx::current_frame();
        bool cut = !g.haveCamera;
        if (!cut && frame != g.lastFrame) {  // (WWPC_HD_STRESS runs a frame several times: not a cut)
            const float dx = eye[0] - g.lastEye[0], dy = eye[1] - g.lastEye[1], dz = eye[2] - g.lastEye[2];
            const float turn =
                forward[0] * g.lastForward[0] + forward[1] * g.lastForward[1] + forward[2] * g.lastForward[2];
            cut = frame != g.lastFrame + 1 || dx * dx + dy * dy + dz * dz > 400.0f * 400.0f || !(turn > 0.9f) ||
                  !(std::fabs(view->mFovy - g.lastFovy) <= 2.0f);
        }
        if (cut) {
            reset_temporal();
        }
        std::copy(std::begin(eye), std::end(eye), std::begin(g.lastEye));
        std::copy(std::begin(forward), std::end(forward), std::begin(g.lastForward));
        g.lastFovy = view->mFovy;
        g.lastFrame = frame;
        g.haveCamera = true;
    }
    // Both effects are tuned for the normal field of view; zoomed in (the telescope, the camera of
    // some cutscenes) the sun and the lamps fill the screen: fade them out below ~40 degrees.
    const float fovy = std::isfinite(view->mFovy) ? view->mFovy : 0.0f;
    float zoomFade = smoothstep(28.0f, 42.0f, fovy);
    // Looking through the telescope: never, whatever its zoom.
    if (dComIfGp_checkPlayerStatus0(0, daPyStts0_TELESCOPE_LOOK_e) != 0) {
        zoomFade = 0.0f;
    }

    // --- Sun ---
    // Smoothed so weather and stage changes never pop.
    g.fade += ((raysOn ? sun_presence() : 0.0f) - g.fade) * (1.0f - std::exp(-dt / 0.4f));
    float sunStrength = 0.0f, sunU = 0.5f, sunV = -1.0f, warm = 0.0f;
    camera_process_class* camera = (camera_process_class*)dComIfGp_getCamera(0);
    if (g.fade > 0.002f && camera != nullptr && dKy_getEnvlight().mpSunPacket != nullptr) {
        // The sun direction from the eye of camera 0 (whose eye dKyr_sun_move placed it from).
        const cXyz& sunPos = dKy_getEnvlight().mpSunPacket->mPos[0];
        const cXyz& eye = camera->view.mLookat.mEye;
        float dir[3] = {sunPos.x - eye.x, sunPos.y - eye.y, sunPos.z - eye.z};
        // dKyr_sun_move puts the sun 8000 units from that eye: anything else is a stale position
        // (the camera jumped since, or the sun was not moved this frame), not the sun.
        const float sunDistance = std::sqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
        const bool sunSane = std::isfinite(sunDistance) && sunDistance > 6000.0f && sunDistance < 10000.0f;
        // WWPC_SUN_RAYS_SWEEP=seconds (tests only): the sun turns all the way around the camera (at
        // ~12 degrees of elevation) in that time, to check every sun position, behind included.
        static const float s_sweep = std::getenv("WWPC_SUN_RAYS_SWEEP") != nullptr ? (float)std::atof(std::getenv("WWPC_SUN_RAYS_SWEEP")) : 0.0f;
        if (s_sweep > 0.0f) {
            static const auto s_start = now;
            const float yaw = std::chrono::duration<float>(now - s_start).count() / s_sweep * 6.2831853f;
            dir[0] = std::cos(yaw) * 8000.0f;
            dir[1] = 1700.0f;
            dir[2] = std::sin(yaw) * 8000.0f;
        }
        const float len = std::sqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
        if ((sunSane || s_sweep > 0.0f) && std::isfinite(len) && len > 1.0f) {
            // A point at infinity: the view rotation only.
            const auto& v = view->mViewMtx;
            float vs[3];
            for (int r = 0; r < 3; ++r) {
                vs[r] = (v[r][0] * dir[0] + v[r][1] * dir[1] + v[r][2] * dir[2]) / len;
            }
            // cos(angle between the view axis and the sun): nothing with the sun beside or behind
            // the camera (no projection anywhere near w = 0), full within ~53 degrees (a sun in the
            // corner of a wide screen), nothing past ~75.
            const float facing = smoothstep(0.26f, 0.6f, -vs[2]);
            if (facing > 0.0f && std::isfinite(vs[0]) && std::isfinite(vs[1]) && std::isfinite(vs[2]) &&
                proj.to_screen(vs, sunU, sunV) && std::isfinite(sunU) && std::isfinite(sunV)) {
                // Full strength with the sun on screen, gone 0.4 of a screen past the edge (its shafts
                // still reach in from just outside).
                const float outside =
                    std::max(std::max(std::fabs(sunU - 0.5f), std::fabs(sunV - 0.5f)) - 0.5f, 0.0f);
                sunStrength = opt.intensity * 2.2f * g.fade * facing * zoomFade *
                              (1.0f - smoothstep(0.0f, 0.4f, outside));
                sunU = std::clamp(sunU, -0.4f, 1.4f);
                sunV = std::clamp(sunV, -0.4f, 1.4f);
                // Warm, a bit stronger toward sunrise and sunset (low sun), when the sky is warm too.
                warm = 1.0f - smoothstep(0.05f, 0.5f, std::clamp(dir[1] / len, 0.0f, 1.0f));
            }
        }
    }
    if (!(sunStrength >= 0.002f) || !std::isfinite(sunStrength)) {
        sunStrength = 0.0f;
        sunU = 0.5f;
        sunV = -1.0f;
    }

    // --- Lights ---
    Candidate lights[kMaxLights];
    int lightCount = 0;
    if (halosOn) {
        // Subtle in daylight, full at night and indoors.
        const float night = 1.0f - 0.75f * sun_presence();
        if (zoomFade > 0.0f) {
            lightCount = gather_lights(view, 1.0f, opt.halosIntensity * 1.1f * night * zoomFade, lights);
        }
    }

    if (sunStrength == 0.0f && lightCount == 0) {
        reset_temporal();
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
        std::fprintf(stderr, "[pc] sun rays: no color/depth snapshot, disabled\n");
        g.failed = true;
        return;
    }
    // Half of the window's resolution, whatever the render scale.
    const float divisor = 2.0f * pc_display_render_scale();
    const uint32_t width = (uint32_t)((float)resolved.width / divisor);
    const uint32_t height = (uint32_t)((float)resolved.height / divisor);
    if (width < 16 || height < 16 || !ensure_targets(width, height)) {
        return;
    }

    RayUniforms u{};
    u.tint[0] = 1.0f;
    u.tint[1] = 0.86f - 0.08f * warm;
    u.tint[2] = 0.62f - 0.14f * warm;
    u.tint[3] = sunStrength * (1.0f + 0.4f * warm);
    u.sun[0] = sunU;
    u.sun[1] = sunV;
    u.sun[2] = (float)resolved.width / (float)resolved.height;
    u.sun[3] = 6.0f;  // emission falloff: e^-1 at 0.4 screen height from the sun
    u.params[0] = 0.95f;
    u.params[1] = 0.965f;
    // Exponential smoothing, ~0.25 s time constant for the sun, 0.5 s for the lights.
    u.timing[0] = dt > 0.0f ? 1.0f - std::exp(-dt / 0.25f) : 1.0f;
    u.timing[1] = 0.035f;  // the sun disc's radius on screen, roughly
    u.timing[2] = dt > 0.0f ? 1.0f - std::exp(-dt / 0.5f) : 1.0f;
    u.timing[3] = 0.75f;  // at most this much light added anywhere (linear, ~0.8 of white in gamma)
    u.flags[0] = (uint32_t)std::clamp(opt.debug, 0, 2);
    u.flags[1] = (sunStrength > 0.0f && !g.sunWasActive) ? 1u : 0u;
    g.sunWasActive = sunStrength > 0.0f;

    // Stable slots per light, so each one's smoothed visibility follows it; a light new in its slot
    // (color.w = 1) fades in from zero.
    const void* newKeys[kMaxLights] = {};
    bool placed[kMaxLights] = {};
    for (int i = 0; i < lightCount; ++i) {
        for (int s = 0; s < kMaxLights; ++s) {
            if (g.slotKeys[s] == lights[i].key) {
                newKeys[s] = lights[i].key;
                u.lights[s] = lights[i].u;
                placed[i] = true;
                break;
            }
        }
    }
    for (int i = 0; i < lightCount; ++i) {
        for (int s = 0; s < kMaxLights && !placed[i]; ++s) {
            if (newKeys[s] == nullptr) {
                newKeys[s] = lights[i].key;
                u.lights[s] = lights[i].u;
                u.lights[s].color[3] = 1.0f;
                placed[i] = true;
            }
        }
    }
    // A light needs ~0.2 s in its slot before its halo shows: one-frame effect lights never do.
    for (int s = 0; s < kMaxLights; ++s) {
        g.slotAge[s] = newKeys[s] == nullptr ? 0
                       : newKeys[s] == g.slotKeys[s] ? std::min(g.slotAge[s] + 1, 1000)
                                                     : 0;
        if (g.slotAge[s] < 6) {
            u.lights[s].color[0] = u.lights[s].color[1] = u.lights[s].color[2] = 0.0f;
        }
    }
    std::copy(std::begin(newKeys), std::end(newKeys), std::begin(g.slotKeys));

    const gfx::Range range = gfx::push_uniform(reinterpret_cast<const uint8_t*>(&u), sizeof(u));
    if (range.size == 0) {
        return;
    }
    ComputePayload cp{};
    cp.scene = resolved.color.Get();
    cp.depth = resolved.depth.Get();
    cp.emission = g.targets.emissionView.Get();
    cp.longPass = g.targets.longView.Get();
    cp.shortPass = g.targets.shortView.Get();
    cp.uniformOffset = range.offset;
    cp.uniformSize = range.size;
    cp.width = width;
    cp.height = height;
    cp.rays = sunStrength > 0.0f ? 1u : 0u;
    if (!gfx::push_encoder_task(g.computeTask, &cp, sizeof(cp))) {
        return;
    }
    float trim = 0.0f;
    if (dCamera_c* camera = dCam_getBody(); camera != nullptr && mDoMch_render_c::getEfbHeight() > 0) {
        trim = std::clamp(camera->TrimHeight() / (float)mDoMch_render_c::getEfbHeight(), 0.0f, 0.5f);
    }
    const CompositePayload dp{resolved.color.Get(), g.targets.shortView.Get(), range.offset, range.size, trim};
    gfx::push_custom_draw(g.drawType, &dp, sizeof(dp));
}
}  // namespace

// WWPC_HD_STRESS=N (benchmarks only, the picture is wrong): the effect runs N times per frame, so its
// GPU cost shows in the frame rate even when the frame is far under budget.
void pc_hd_godrays_apply(const view_class* view) {
    static const int s_repeat = std::getenv("WWPC_HD_STRESS") != nullptr ? std::max(1, std::atoi(std::getenv("WWPC_HD_STRESS"))) : 1;
    for (int i = 0; i < s_repeat; ++i) {
        apply(view);
    }
}
