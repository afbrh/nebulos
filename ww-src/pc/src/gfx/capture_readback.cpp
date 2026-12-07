// The picture box's screen capture read back from the GPU (see pc/include/pc/capture_readback.h).
//
// On the GameCube, mDoGph_screenCapture copies part of the EFB to main memory (GXCopyTex, I8 or
// RGB565) and the CPU then compresses it to the CMPR picture kept in the save. Aurora keeps EFB copies
// on the GPU only, so the CPU read uninitialized memory and the I8 range check (16..235) halted the
// game. Here the EFB is snapshotted at the same point, a compute pass box-filters the copied rectangle
// down to the picture size, the result is copied to a mappable buffer, and once the map completes (a
// frame or two later) the game thread writes it in the GX layout the encoder expects.
//
// The same pass, without filtering and keeping the alpha, stands in for GXPeekARGB: the picture box's
// subject check (dSnap_packet::Judge) draws each subject's index into the EFB alpha and peeks it.
#include "pc/capture_readback.h"

#include <aurora/gfx.hpp>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/gx/GXEnum.h>
#include <webgpu/webgpu.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <type_traits>
#include <vector>

namespace gfx = aurora::gfx;

namespace {

const char* const kShader = R"(
struct Params {
    origin: vec2f,   // top-left of the copied rectangle, in snapshot pixels
    step: vec2f,     // snapshot pixels per picture pixel
    dst_size: vec2u,
    mode: u32,       // 0: box-filtered color, 1: the texel under the pixel's centre, with its alpha
    _pad: u32,
}

@group(0) @binding(0) var scene: texture_2d<f32>;
@group(0) @binding(1) var<storage, read_write> out_px: array<u32>;
@group(0) @binding(2) var<uniform> params: Params;

@compute
@workgroup_size(8, 8, 1)
fn main(@builtin(global_invocation_id) id: vec3<u32>) {
    if any(id.xy >= params.dst_size) {
        return;
    }
    let size = vec2i(textureDimensions(scene));
    let lo = params.origin + vec2f(id.xy) * params.step;
    if params.mode == 1u {
        let p = lo + 0.5 * params.step;
        let t = textureLoad(scene, clamp(vec2i(floor(p)), vec2i(0i), size - 1i), 0i);
        out_px[id.y * params.dst_size.x + id.x] = pack4x8unorm(clamp(t, vec4f(0.0), vec4f(1.0)));
        return;
    }
    // Box filter over the source footprint (at most 8x8 taps).
    let taps = clamp(vec2i(ceil(params.step)), vec2i(1i), vec2i(8i));
    var sum = vec3f(0.0);
    for (var ty = 0i; ty < taps.y; ty++) {
        for (var tx = 0i; tx < taps.x; tx++) {
            let p = lo + (vec2f(f32(tx), f32(ty)) + 0.5) * params.step / vec2f(taps);
            sum += textureLoad(scene, clamp(vec2i(floor(p)), vec2i(0i), size - 1i), 0i).rgb;
        }
    }
    let c = clamp(sum / f32(taps.x * taps.y), vec3f(0.0), vec3f(1.0));
    out_px[id.y * params.dst_size.x + id.x] = pack4x8unorm(vec4f(c, 1.0));
}
)";

struct Params {
    float origin[2];
    float step[2];
    uint32_t dstSize[2];
    uint32_t mode;
    uint32_t pad;
};

struct Payload {
    WGPUTextureView scene;
    WGPUBuffer storage;
    WGPUBuffer readback;
    uint32_t uniformOffset;
    uint32_t uniformSize;
    uint32_t width;
    uint32_t height;
    uint32_t generation;
    uint32_t job;
};
static_assert(sizeof(Payload) <= gfx::InlineDrawPayloadSize);
static_assert(std::is_trivially_copyable_v<Payload>);

enum class State { Idle, Pending, Ready, Failed };

// One read back in flight: the picture box's capture, or the subject check's EFB peek (they can
// be requested in the same frame).
enum { kJobCapture, kJobPeek, kJobCount };

struct Job {
    State state = State::Idle;
    uint32_t generation = 0;
    int width = 0, height = 0;
    int polls = 0;
    wgpu::Buffer storage, readback;
    std::vector<uint32_t> pixels;  // RGBA8 (pack4x8unorm: R in the low byte)
};

struct {
    bool initialized = false;
    bool failed = false;
    wgpu::Device device;
    wgpu::ComputePipeline pipeline;
    WGPUBindGroupLayout layout = nullptr;
    gfx::EncoderTaskId task = gfx::InvalidEncoderTask;

    std::mutex mutex;  // the jobs: the map callback may run on another thread
    Job jobs[kJobCount];
} g;

void encoder_task(const gfx::EncoderTaskContext& ctx, const wgpu::CommandEncoder& cmd, const void* payload,
                  size_t payloadSize, void*);
void after_submit(const gfx::EncoderTaskCompletionContext& ctx, const void* payload, size_t payloadSize, void*);

bool init() {
    g.initialized = true;
    g.device = gfx::device();
    if (!g.device) {
        return false;
    }
    wgpu::ShaderSourceWGSL wgsl;
    wgsl.code = kShader;
    wgpu::ShaderModuleDescriptor moduleDesc;
    moduleDesc.nextInChain = &wgsl;
    moduleDesc.label = "Capture readback";
    wgpu::ComputePipelineDescriptor desc;
    desc.label = "Capture readback";
    desc.compute.module = g.device.CreateShaderModule(&moduleDesc);
    desc.compute.entryPoint = "main";
    g.pipeline = g.device.CreateComputePipeline(&desc);
    if (!g.pipeline || (g.layout = wgpuComputePipelineGetBindGroupLayout(g.pipeline.Get(), 0)) == nullptr) {
        std::fprintf(stderr, "[pc] capture readback: compute pipeline failed\n");
        return false;
    }
    gfx::EncoderTaskDescriptor taskDesc;
    taskDesc.label = "Capture readback";
    taskDesc.callback = encoder_task;
    taskDesc.afterSubmit = after_submit;
    g.task = gfx::register_encoder_task_type(taskDesc);
    return g.task != gfx::InvalidEncoderTask;
}

// Render worker, between two EFB passes.
void encoder_task(const gfx::EncoderTaskContext& ctx, const wgpu::CommandEncoder& cmd, const void* payload,
                  size_t payloadSize, void*) {
    if (payloadSize != sizeof(Payload)) {
        return;
    }
    Payload d;
    std::memcpy(&d, payload, sizeof(d));
    const uint64_t bytes = (uint64_t)d.width * d.height * 4;
    WGPUBindGroupEntry entries[3] = {WGPU_BIND_GROUP_ENTRY_INIT, WGPU_BIND_GROUP_ENTRY_INIT,
                                     WGPU_BIND_GROUP_ENTRY_INIT};
    entries[0].binding = 0;
    entries[0].textureView = d.scene;
    entries[1].binding = 1;
    entries[1].buffer = d.storage;
    entries[1].size = bytes;
    entries[2].binding = 2;
    entries[2].buffer = ctx.uniformBuffer.Get();
    entries[2].offset = d.uniformOffset;
    entries[2].size = d.uniformSize;
    WGPUBindGroupDescriptor desc = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    desc.layout = g.layout;
    desc.entryCount = 3;
    desc.entries = entries;
    WGPUBindGroup group = wgpuDeviceCreateBindGroup(ctx.device.Get(), &desc);
    if (group == nullptr) {
        return;
    }
    wgpu::ComputePassDescriptor passDesc;
    passDesc.label = "Capture readback";
    wgpu::ComputePassEncoder pass = cmd.BeginComputePass(&passDesc);
    pass.SetPipeline(g.pipeline);
    wgpuComputePassEncoderSetBindGroup(pass.Get(), 0, group, 0, nullptr);
    pass.DispatchWorkgroups((d.width + 7) / 8, (d.height + 7) / 8, 1);
    pass.End();
    wgpuBindGroupRelease(group);
    wgpuCommandEncoderCopyBufferToBuffer(cmd.Get(), d.storage, 0, d.readback, 0, bytes);
}

// Render worker, once the frame holding the copy is submitted: map the result.
void after_submit(const gfx::EncoderTaskCompletionContext&, const void* payload, size_t payloadSize, void*) {
    if (payloadSize != sizeof(Payload)) {
        return;
    }
    Payload d;
    std::memcpy(&d, payload, sizeof(d));
    if (d.job >= kJobCount) {
        return;
    }
    wgpu::Buffer readback;
    {
        std::lock_guard lock{g.mutex};
        const Job& job = g.jobs[d.job];
        if (d.generation != job.generation || job.state != State::Pending) {
            return;
        }
        readback = job.readback;
    }
    const uint64_t bytes = (uint64_t)d.width * d.height * 4;
    readback.MapAsync(wgpu::MapMode::Read, 0, bytes, wgpu::CallbackMode::AllowSpontaneous,
                      [jobIndex = d.job, generation = d.generation, bytes, readback](wgpu::MapAsyncStatus status,
                                                                                     wgpu::StringView) {
                          std::lock_guard lock{g.mutex};
                          Job& job = g.jobs[jobIndex];
                          if (generation != job.generation || job.state != State::Pending) {
                              return;
                          }
                          const void* mapped = status == wgpu::MapAsyncStatus::Success
                                                   ? readback.GetConstMappedRange(0, bytes)
                                                   : nullptr;
                          if (mapped != nullptr) {
                              job.pixels.resize(bytes / 4);
                              std::memcpy(job.pixels.data(), mapped, bytes);
                              job.state = State::Ready;
                          } else {
                              std::fprintf(stderr, "[pc] capture readback: map failed\n");
                              job.state = State::Failed;
                          }
                          if (status == wgpu::MapAsyncStatus::Success) {
                              readback.Unmap();
                          }
                      });
}

uint8_t luma_i8(uint32_t px) {
    // The GameCube's EFB to I8 copy: BT.601 limited range, 16..235.
    const float r = (float)(px & 0xFF), gr = (float)((px >> 8) & 0xFF), b = (float)((px >> 16) & 0xFF);
    return (uint8_t)std::clamp((int)(16.0f + 0.257f * r + 0.504f * gr + 0.098f * b + 0.5f), 16, 235);
}

// Snapshots the EFB and starts reading back the logical rectangle (x, y, w, h) as dstW x dstH
// pixels into the job (mode: see the shader).
bool request(int jobIndex, int x, int y, int w, int h, int dstW, int dstH, uint32_t mode) {
    Job& job = g.jobs[jobIndex];
    {
        std::lock_guard lock{g.mutex};
        ++job.generation;
        job.state = State::Idle;
        job.polls = 0;
        job.width = dstW;
        job.height = dstH;
    }
    if (g.failed || dstW <= 0 || dstH <= 0 || w <= 0 || h <= 0) {
        return false;
    }
    if (!g.initialized && !init()) {
        g.failed = true;
        return false;
    }
    // Everything the game drew so far must be in Aurora's recorder before the pass break.
    AuroraGXSync();
    if (gfx::is_offscreen()) {
        return false;
    }
    gfx::ResolveDesc resolveDesc;
    resolveDesc.color = true;
    resolveDesc.depth = false;
    gfx::ResolvedTargets resolved;
    if (!gfx::resolve_pass(resolveDesc, resolved) || !resolved.color) {
        return false;
    }
    // Logical coordinates (fbWidth x efbHeight, 640x480) to snapshot pixels, like Aurora's own
    // copies (map_logical_scissor).
    const float sx = (float)resolved.width / 640.0f, sy = (float)resolved.height / 480.0f;
    Params p{};
    p.origin[0] = (float)x * sx;
    p.origin[1] = (float)y * sy;
    p.step[0] = (float)w * sx / (float)dstW;
    p.step[1] = (float)h * sy / (float)dstH;
    p.dstSize[0] = (uint32_t)dstW;
    p.dstSize[1] = (uint32_t)dstH;
    p.mode = mode;
    const gfx::Range range = gfx::push_uniform(reinterpret_cast<const uint8_t*>(&p), sizeof(p));
    if (range.size == 0) {
        return false;
    }
    const uint64_t bytes = (uint64_t)dstW * dstH * 4;
    wgpu::BufferDescriptor storageDesc;
    storageDesc.label = "Capture readback storage";
    storageDesc.usage = wgpu::BufferUsage::Storage | wgpu::BufferUsage::CopySrc;
    storageDesc.size = bytes;
    wgpu::BufferDescriptor readbackDesc;
    readbackDesc.label = "Capture readback";
    readbackDesc.usage = wgpu::BufferUsage::MapRead | wgpu::BufferUsage::CopyDst;
    readbackDesc.size = bytes;
    wgpu::Buffer storage = g.device.CreateBuffer(&storageDesc);
    wgpu::Buffer readback = g.device.CreateBuffer(&readbackDesc);
    if (!storage || !readback) {
        return false;
    }
    Payload d{resolved.color.Get(), storage.Get(), readback.Get(), range.offset, range.size,
              (uint32_t)dstW, (uint32_t)dstH, 0, (uint32_t)jobIndex};
    {
        std::lock_guard lock{g.mutex};
        d.generation = job.generation;
        job.storage = storage;
        job.readback = readback;
        job.state = State::Pending;
    }
    if (!gfx::push_encoder_task(g.task, &d, sizeof(d))) {
        std::lock_guard lock{g.mutex};
        job.state = State::Idle;
        return false;
    }
    return true;
}

// 1 with the job's pixels moved to pixels (empty if the read back failed or nothing was
// requested; the job is then idle), 0 while the GPU has not answered yet.
int take(int jobIndex, int width, int height, std::vector<uint32_t>& pixels) {
    std::lock_guard lock{g.mutex};
    Job& job = g.jobs[jobIndex];
    // The map normally completes within two frames; after ~2 s give up.
    if (job.state == State::Pending && ++job.polls < 120) {
        return 0;
    }
    if (job.state == State::Ready && job.width == width && job.height == height) {
        pixels.swap(job.pixels);
    } else if (job.state != State::Idle) {
        std::fprintf(stderr, "[pc] capture readback: no result (job %d, state %d)\n", jobIndex, (int)job.state);
    }
    job.state = State::Idle;
    job.storage = nullptr;
    job.readback = nullptr;
    ++job.generation;
    return 1;
}

}  // namespace

bool pc_capture_readback_request(int x, int y, int w, int h, int dstW, int dstH) {
    return request(kJobCapture, x, y, w, h, dstW, dstH, 0);
}

bool pc_efb_peek_request(int x, int y, int w, int h) {
    return request(kJobPeek, x, y, w, h, w, h, 1);
}

int pc_efb_peek_take(uint32_t* dst, int w, int h) {
    std::vector<uint32_t> pixels;
    if (take(kJobPeek, w, h, pixels) == 0) {
        return 0;
    }
    if (pixels.empty()) {
        return -1;
    }
    // GXPeekARGB's layout: A in the high byte, then R, G, B.
    for (size_t i = 0; i < pixels.size(); i++) {
        const uint32_t px = pixels[i];
        dst[i] = (px & 0xFF000000u) | (px & 0xFFu) << 16 | (px & 0xFF00u) | (px >> 16 & 0xFFu);
    }
    return 1;
}

bool pc_capture_readback_store(void* dst, uint32_t fmt, int width, int height) {
    std::vector<uint32_t> pixels;
    if (take(kJobCapture, width, height, pixels) == 0) {
        return false;
    }
    if (pixels.empty()) {
        pixels.assign((size_t)width * height, 0xFF808080u);
    }
    uint8_t* out = static_cast<uint8_t*>(dst);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const uint32_t px = pixels[(size_t)y * width + x];
            const uint32_t r = px & 0xFF, gr = (px >> 8) & 0xFF, b = (px >> 16) & 0xFF;
            if (fmt == GX_TF_I8) {
                // 8x4 tiles of 32 bytes.
                out[(y / 4) * width * 4 + (x / 8) * 32 + (y % 4) * 8 + (x % 8)] = luma_i8(px);
            } else if (fmt == GX_TF_RGB565) {
                // 4x4 tiles of 32 bytes; encode_s3tc reads the texels as native u16.
                const uint16_t c = (uint16_t)(((r >> 3) << 11) | ((gr >> 2) << 5) | (b >> 3));
                std::memcpy(&out[(y / 4) * width * 8 + (x / 4) * 32 + (y % 4) * 8 + (x % 4) * 2], &c, 2);
            } else if (fmt == GX_TF_RGBA8) {
                // 4x4 tiles of 64 bytes: the AR pairs, then the GB pairs.
                uint8_t* t = &out[(y / 4) * width * 16 + (x / 4) * 64 + ((y % 4) * 4 + (x % 4)) * 2];
                t[0] = 0xFF;
                t[1] = (uint8_t)r;
                t[32] = (uint8_t)gr;
                t[33] = (uint8_t)b;
            }
        }
    }
    return true;
}
