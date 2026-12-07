// Screen-space ambient occlusion (see pc/include/pc/hd_effects.h).
//
// Port of Dusklight's ao_mod (the Twilight Princess PC port), called straight on Aurora instead of
// through its mod services. After the opaque scene lists, the EFB depth is resolved and a compute
// chain (depth MIP prefilter, GTAO, two spatial denoise passes) runs between two EFB passes; a
// fullscreen draw then multiplies the visibility over the scene, before the translucent lists,
// particles and the 2D.
//
// The WGSL below is ported from Bevy Engine's SSAO (crates/bevy_pbr/src/ssao, v0.13.2, MIT OR
// Apache-2.0), itself based on Intel XeGTAO (MIT); see pc/src/gfx/licenses/.
//
// Normals are rebuilt from depth: Aurora's normal attachment needs msaa = 1 and is only written
// by draws with a normal attribute, which leaves out most of Wind Waker's (vertex-lit) BG models.
#include "pc/hd_effects.h"

#include "f_op/f_op_view.h"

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

// --- Shaders ---

const char* const kUniforms = R"(
struct Uniforms {
    projection: mat4x4f,
    inverse_projection: mat4x4f,
    size: vec2f,        // AO chain size in pixels (MIP 0 of the preprocessed depth)
    inv_size: vec2f,
    depth_scale: vec2f, // depth snapshot pixels per chain pixel (1 or 2)
    effect_radius: f32, // view-space units
    intensity: f32,
    slice_count: f32,
    samples_per_slice_side: f32,
    fade_start: f32,    // view distance where the AO starts fading out
    fade_end: f32,
    debug_view: u32,
    _pad0: u32,
    _pad1: u32,
    _pad2: u32,
    world_from_view: mat4x4f,
    water: vec4f,       // x: 1 on stages with the sea, y: sea level (world)
}
)";

// Bevy preprocess_depth.wgsl. PORT (from Dusklight): textureLoad instead of gathers (r32float is
// unfilterable), r32float storage, MIP 4 in its own entry point (4 storage textures per stage).
const char* const kPreprocessShader = R"(
@group(0) @binding(0) var input_depth: texture_2d<f32>;
@group(0) @binding(1) var preprocessed_depth_mip0: texture_storage_2d<r32float, write>;
@group(0) @binding(2) var preprocessed_depth_mip1: texture_storage_2d<r32float, write>;
@group(0) @binding(3) var preprocessed_depth_mip2: texture_storage_2d<r32float, write>;
@group(0) @binding(4) var preprocessed_depth_mip3: texture_storage_2d<r32float, write>;
@group(0) @binding(5) var<uniform> uniforms: Uniforms;
@group(0) @binding(6) var preprocessed_depth_mip3_in: texture_2d<f32>;
@group(0) @binding(7) var preprocessed_depth_mip4: texture_storage_2d<r32float, write>;

fn load_input_depth(pixel_coordinates: vec2<i32>) -> f32 {
    let input_size = vec2<i32>(textureDimensions(input_depth));
    let coordinates = clamp(vec2<i32>(vec2<f32>(pixel_coordinates) * uniforms.depth_scale),
        vec2<i32>(0i), input_size - 1i);
    return textureLoad(input_depth, coordinates, 0i).r;
}

fn weighted_average(depth0: f32, depth1: f32, depth2: f32, depth3: f32) -> f32 {
    let depth_range_scale_factor = 0.75;
    let effect_radius = depth_range_scale_factor * 0.5 * 1.457;
    let falloff_range = 0.615 * effect_radius;
    let falloff_from = effect_radius * (1.0 - 0.615);
    let falloff_mul = -1.0 / falloff_range;
    let falloff_add = falloff_from / falloff_range + 1.0;

    let min_depth = min(min(depth0, depth1), min(depth2, depth3));
    let weight0 = saturate((depth0 - min_depth) * falloff_mul + falloff_add);
    let weight1 = saturate((depth1 - min_depth) * falloff_mul + falloff_add);
    let weight2 = saturate((depth2 - min_depth) * falloff_mul + falloff_add);
    let weight3 = saturate((depth3 - min_depth) * falloff_mul + falloff_add);
    let weight_total = weight0 + weight1 + weight2 + weight3;

    return ((weight0 * depth0) + (weight1 * depth1) + (weight2 * depth2) + (weight3 * depth3)) / weight_total;
}

var<workgroup> previous_mip_depth: array<array<f32, 8>, 8>;

@compute
@workgroup_size(8, 8, 1)
fn preprocess_depth(@builtin(global_invocation_id) global_id: vec3<u32>, @builtin(local_invocation_id) local_id: vec3<u32>) {
    let base_coordinates = vec2<i32>(global_id.xy);

    let pixel_coordinates0 = base_coordinates * 2i;
    let pixel_coordinates1 = pixel_coordinates0 + vec2<i32>(1i, 0i);
    let pixel_coordinates2 = pixel_coordinates0 + vec2<i32>(0i, 1i);
    let pixel_coordinates3 = pixel_coordinates0 + vec2<i32>(1i, 1i);
    let depth0 = load_input_depth(pixel_coordinates0);
    let depth1 = load_input_depth(pixel_coordinates1);
    let depth2 = load_input_depth(pixel_coordinates2);
    let depth3 = load_input_depth(pixel_coordinates3);
    textureStore(preprocessed_depth_mip0, pixel_coordinates0, vec4<f32>(depth0, 0.0, 0.0, 0.0));
    textureStore(preprocessed_depth_mip0, pixel_coordinates1, vec4<f32>(depth1, 0.0, 0.0, 0.0));
    textureStore(preprocessed_depth_mip0, pixel_coordinates2, vec4<f32>(depth2, 0.0, 0.0, 0.0));
    textureStore(preprocessed_depth_mip0, pixel_coordinates3, vec4<f32>(depth3, 0.0, 0.0, 0.0));

    let depth_mip1 = weighted_average(depth0, depth1, depth2, depth3);
    textureStore(preprocessed_depth_mip1, base_coordinates, vec4<f32>(depth_mip1, 0.0, 0.0, 0.0));
    previous_mip_depth[local_id.x][local_id.y] = depth_mip1;

    workgroupBarrier();

    if all(local_id.xy % vec2<u32>(2u) == vec2<u32>(0u)) {
        let mip2_depth0 = previous_mip_depth[local_id.x + 0u][local_id.y + 0u];
        let mip2_depth1 = previous_mip_depth[local_id.x + 1u][local_id.y + 0u];
        let mip2_depth2 = previous_mip_depth[local_id.x + 0u][local_id.y + 1u];
        let mip2_depth3 = previous_mip_depth[local_id.x + 1u][local_id.y + 1u];
        let depth_mip2 = weighted_average(mip2_depth0, mip2_depth1, mip2_depth2, mip2_depth3);
        textureStore(preprocessed_depth_mip2, base_coordinates / 2i, vec4<f32>(depth_mip2, 0.0, 0.0, 0.0));
        previous_mip_depth[local_id.x][local_id.y] = depth_mip2;
    }

    workgroupBarrier();

    if all(local_id.xy % vec2<u32>(4u) == vec2<u32>(0u)) {
        let mip3_depth0 = previous_mip_depth[local_id.x + 0u][local_id.y + 0u];
        let mip3_depth1 = previous_mip_depth[local_id.x + 2u][local_id.y + 0u];
        let mip3_depth2 = previous_mip_depth[local_id.x + 0u][local_id.y + 2u];
        let mip3_depth3 = previous_mip_depth[local_id.x + 2u][local_id.y + 2u];
        let depth_mip3 = weighted_average(mip3_depth0, mip3_depth1, mip3_depth2, mip3_depth3);
        textureStore(preprocessed_depth_mip3, base_coordinates / 4i, vec4<f32>(depth_mip3, 0.0, 0.0, 0.0));
        previous_mip_depth[local_id.x][local_id.y] = depth_mip3;
    }
}

@compute
@workgroup_size(8, 8, 1)
fn downsample_mip4(@builtin(global_invocation_id) global_id: vec3<u32>) {
    let base_coordinates = vec2<i32>(global_id.xy);
    let mip3_size = max(vec2<i32>(textureDimensions(preprocessed_depth_mip3_in)), vec2<i32>(1i));
    let coordinates0 = clamp(base_coordinates * 2i, vec2<i32>(0i), mip3_size - 1i);
    let coordinates1 = clamp(base_coordinates * 2i + vec2<i32>(1i, 0i), vec2<i32>(0i), mip3_size - 1i);
    let coordinates2 = clamp(base_coordinates * 2i + vec2<i32>(0i, 1i), vec2<i32>(0i), mip3_size - 1i);
    let coordinates3 = clamp(base_coordinates * 2i + vec2<i32>(1i, 1i), vec2<i32>(0i), mip3_size - 1i);
    let depth0 = textureLoad(preprocessed_depth_mip3_in, coordinates0, 0i).r;
    let depth1 = textureLoad(preprocessed_depth_mip3_in, coordinates1, 0i).r;
    let depth2 = textureLoad(preprocessed_depth_mip3_in, coordinates2, 0i).r;
    let depth3 = textureLoad(preprocessed_depth_mip3_in, coordinates3, 0i).r;
    let depth_mip4 = weighted_average(depth0, depth1, depth2, depth3);
    textureStore(preprocessed_depth_mip4, base_coordinates, vec4<f32>(depth_mip4, 0.0, 0.0, 0.0));
}
)";

// Bevy gtao.wgsl. PORT: own uniform block (GX projection in WebGPU clip space, reversed Z),
// textureLoad with explicit mips, no temporal jitter, r32float storage; normals rebuilt from
// depth; far-plane pixels (sky) skipped; relative depth bias; fade-out with view distance.
const char* const kGtaoShader = R"(
@group(0) @binding(0) var preprocessed_depth: texture_2d<f32>;
@group(0) @binding(1) var hilbert_index_lut: texture_2d<u32>;
@group(0) @binding(2) var ambient_occlusion: texture_storage_2d<r32float, write>;
@group(0) @binding(3) var depth_differences: texture_storage_2d<r32uint, write>;
@group(0) @binding(4) var<uniform> uniforms: Uniforms;

const PI: f32 = 3.141592653589793;
const HALF_PI: f32 = 1.5707963267948966;

fn fast_sqrt(x: f32) -> f32 {
    return bitcast<f32>(0x1fbd1df5 + (bitcast<i32>(x) >> 1u));
}

fn fast_acos(in_x: f32) -> f32 {
    let x = abs(in_x);
    var res = -0.156583 * x + HALF_PI;
    res *= fast_sqrt(1.0 - x);
    return select(PI - res, res, in_x >= 0.0);
}

fn load_noise(pixel_coordinates: vec2<i32>) -> vec2<f32> {
    let index = textureLoad(hilbert_index_lut, pixel_coordinates % 64, 0).r;
    return fract(0.5 + f32(index) * vec2<f32>(0.75487766624669276005, 0.5698402909980532659114));
}

fn load_depth(pixel_coordinates: vec2<i32>, mip_level: i32) -> f32 {
    let mip_size = max(vec2<i32>(uniforms.size) >> vec2<u32>(u32(mip_level)), vec2<i32>(1i));
    let coordinates = clamp(pixel_coordinates, vec2<i32>(0i), mip_size - 1i);
    return textureLoad(preprocessed_depth, coordinates, mip_level).r;
}

fn calculate_neighboring_depth_differences(pixel_coordinates: vec2<i32>) -> f32 {
    let depth_center = load_depth(pixel_coordinates, 0i);
    let depth_left = load_depth(pixel_coordinates + vec2<i32>(-1i, 0i), 0i);
    let depth_top = load_depth(pixel_coordinates + vec2<i32>(0i, -1i), 0i);
    let depth_bottom = load_depth(pixel_coordinates + vec2<i32>(0i, 1i), 0i);
    let depth_right = load_depth(pixel_coordinates + vec2<i32>(1i, 0i), 0i);

    var edge_info = vec4<f32>(depth_left, depth_right, depth_top, depth_bottom) - depth_center;
    let slope_left_right = (edge_info.y - edge_info.x) * 0.5;
    let slope_top_bottom = (edge_info.w - edge_info.z) * 0.5;
    let edge_info_slope_adjusted = edge_info + vec4<f32>(slope_left_right, -slope_left_right, slope_top_bottom, -slope_top_bottom);
    edge_info = min(abs(edge_info), abs(edge_info_slope_adjusted));
    let bias = 0.25;
    let scale = max(depth_center * 0.011, 1e-12);
    edge_info = saturate((1.0 + bias) - edge_info / scale);

    let edge_info_packed = vec4<u32>(pack4x8unorm(edge_info), 0u, 0u, 0u);
    textureStore(depth_differences, pixel_coordinates, edge_info_packed);

    return depth_center;
}

fn reconstruct_view_space_position(depth: f32, uv: vec2<f32>) -> vec3<f32> {
    let clip_xy = vec2<f32>(uv.x * 2.0 - 1.0, 1.0 - 2.0 * uv.y);
    let t = uniforms.inverse_projection * vec4<f32>(clip_xy, depth, 1.0);
    return t.xyz / t.w;
}

fn view_position_at(pixel_coordinates: vec2<i32>) -> vec3<f32> {
    let uv = (vec2<f32>(pixel_coordinates) + 0.5) * uniforms.inv_size;
    return reconstruct_view_space_position(load_depth(pixel_coordinates, 0i), uv);
}

// Face normal from the neighbor on each axis that is closest in depth (keeps silhouettes clean).
fn reconstruct_normal(pixel_coordinates: vec2<i32>, center: vec3<f32>) -> vec3<f32> {
    let l = view_position_at(pixel_coordinates + vec2<i32>(-1i, 0i));
    let r = view_position_at(pixel_coordinates + vec2<i32>(1i, 0i));
    let t = view_position_at(pixel_coordinates + vec2<i32>(0i, -1i));
    let b = view_position_at(pixel_coordinates + vec2<i32>(0i, 1i));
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

fn load_and_reconstruct_view_space_position(uv: vec2<f32>, sample_mip_level: f32) -> vec3<f32> {
    let mip_level = i32(sample_mip_level + 0.5);
    let mip_size = max(vec2<i32>(uniforms.size) >> vec2<u32>(u32(mip_level)), vec2<i32>(1i));
    let depth = load_depth(vec2<i32>(uv * vec2<f32>(mip_size)), mip_level);
    return reconstruct_view_space_position(depth, uv);
}

@compute
@workgroup_size(8, 8, 1)
fn gtao(@builtin(global_invocation_id) global_id: vec3<u32>) {
    let slice_count = uniforms.slice_count;
    let samples_per_slice_side = uniforms.samples_per_slice_side;
    let effect_radius = uniforms.effect_radius;
    let falloff_range = 0.615 * effect_radius;
    let falloff_from = effect_radius * (1.0 - 0.615);
    let falloff_mul = -1.0 / falloff_range;
    let falloff_add = falloff_from / falloff_range + 1.0;

    let pixel_coordinates = vec2<i32>(global_id.xy);
    let uv = (vec2<f32>(pixel_coordinates) + 0.5) * uniforms.inv_size;

    let raw_depth = calculate_neighboring_depth_differences(pixel_coordinates);
    if raw_depth <= 0.0 {
        // far plane: cleared depth (sky)
        textureStore(ambient_occlusion, pixel_coordinates, vec4f(1.0));
        return;
    }
    let surface_position = reconstruct_view_space_position(raw_depth, uv);
    let distance = -surface_position.z;
    if distance >= uniforms.fade_end {
        textureStore(ambient_occlusion, pixel_coordinates, vec4f(1.0));
        return;
    }
    let pixel_normal = reconstruct_normal(pixel_coordinates, surface_position);
    // Avoid depth precision issues (reversed Z: larger is nearer).
    let pixel_position = reconstruct_view_space_position(raw_depth * 1.0005, uv);
    let view_vec = normalize(-pixel_position);

    let noise = load_noise(pixel_coordinates);
    let sample_scale = (-0.5 * effect_radius * uniforms.projection[0][0]) / pixel_position.z;

    var visibility = 0.0;
    for (var slice_t = 0.0; slice_t < slice_count; slice_t += 1.0) {
        let slice = slice_t + noise.x;
        let phi = (PI / slice_count) * slice;
        let omega = vec2<f32>(cos(phi), sin(phi));

        let direction = vec3<f32>(omega.xy, 0.0);
        let orthographic_direction = direction - (dot(direction, view_vec) * view_vec);
        let axis = cross(direction, view_vec);
        let projected_normal = pixel_normal - axis * dot(pixel_normal, axis);
        let projected_normal_length = length(projected_normal);

        let sign_norm = sign(dot(orthographic_direction, projected_normal));
        let cos_norm = saturate(dot(projected_normal, view_vec) / projected_normal_length);
        let n = sign_norm * fast_acos(cos_norm);

        let min_cos_horizon_1 = cos(n + HALF_PI);
        let min_cos_horizon_2 = cos(n - HALF_PI);
        var cos_horizon_1 = min_cos_horizon_1;
        var cos_horizon_2 = min_cos_horizon_2;
        let sample_mul = vec2<f32>(omega.x, -omega.y) * sample_scale;
        for (var sample_t = 0.0; sample_t < samples_per_slice_side; sample_t += 1.0) {
            var sample_noise = (slice_t + sample_t * samples_per_slice_side) * 0.6180339887498948482;
            sample_noise = fract(noise.y + sample_noise);

            var s = (sample_t + sample_noise) / samples_per_slice_side;
            s *= s;
            let sample = s * sample_mul;

            let sample_mip_level = clamp(log2(length(sample * uniforms.size)) - 3.3, 0.0, 4.0);
            let sample_position_1 = load_and_reconstruct_view_space_position(uv + sample, sample_mip_level);
            let sample_position_2 = load_and_reconstruct_view_space_position(uv - sample, sample_mip_level);

            let sample_difference_1 = sample_position_1 - pixel_position;
            let sample_difference_2 = sample_position_2 - pixel_position;
            let sample_distance_1 = max(length(sample_difference_1), 1e-6);
            let sample_distance_2 = max(length(sample_difference_2), 1e-6);
            var sample_cos_horizon_1 = dot(sample_difference_1 / sample_distance_1, view_vec);
            var sample_cos_horizon_2 = dot(sample_difference_2 / sample_distance_2, view_vec);

            let weight_1 = saturate(sample_distance_1 * falloff_mul + falloff_add);
            let weight_2 = saturate(sample_distance_2 * falloff_mul + falloff_add);
            sample_cos_horizon_1 = mix(min_cos_horizon_1, sample_cos_horizon_1, weight_1);
            sample_cos_horizon_2 = mix(min_cos_horizon_2, sample_cos_horizon_2, weight_2);

            cos_horizon_1 = max(cos_horizon_1, sample_cos_horizon_1);
            cos_horizon_2 = max(cos_horizon_2, sample_cos_horizon_2);
        }

        let horizon_1 = fast_acos(cos_horizon_1);
        let horizon_2 = -fast_acos(cos_horizon_2);
        let v1 = (cos_norm + 2.0 * horizon_1 * sin(n) - cos(2.0 * horizon_1 - n)) / 4.0;
        let v2 = (cos_norm + 2.0 * horizon_2 * sin(n) - cos(2.0 * horizon_2 - n)) / 4.0;
        visibility += projected_normal_length * (v1 + v2);
    }
    visibility /= slice_count;
    visibility = clamp(visibility, 0.03, 1.0);
    let fade = saturate((distance - uniforms.fade_start) / max(uniforms.fade_end - uniforms.fade_start, 1.0));
    visibility = mix(visibility, 1.0, fade);

    textureStore(ambient_occlusion, pixel_coordinates, vec4<f32>(visibility, 0.0, 0.0, 0.0));
}
)";

// Bevy spatial_denoise.wgsl. PORT (from Dusklight): explicit loads instead of gathers; the center
// sample weighted as in XeGTAO.
const char* const kDenoiseShader = R"(
@group(0) @binding(0) var ambient_occlusion_noisy: texture_2d<f32>;
@group(0) @binding(1) var depth_differences: texture_2d<u32>;
@group(0) @binding(2) var ambient_occlusion: texture_storage_2d<r32float, write>;
@group(0) @binding(3) var<uniform> uniforms: Uniforms;

fn clamp_coordinates(pixel_coordinates: vec2<i32>) -> vec2<i32> {
    return clamp(pixel_coordinates, vec2<i32>(0i), vec2<i32>(uniforms.size) - 1i);
}

fn load_edges(pixel_coordinates: vec2<i32>) -> vec4<f32> {
    return unpack4x8unorm(textureLoad(depth_differences, clamp_coordinates(pixel_coordinates), 0i).r);
}

fn load_visibility(pixel_coordinates: vec2<i32>) -> f32 {
    return textureLoad(ambient_occlusion_noisy, clamp_coordinates(pixel_coordinates), 0i).r;
}

@compute
@workgroup_size(8, 8, 1)
fn spatial_denoise(@builtin(global_invocation_id) global_id: vec3<u32>) {
    let pixel_coordinates = vec2<i32>(global_id.xy);

    let left_edges = load_edges(pixel_coordinates + vec2<i32>(-1i, 0i));
    let right_edges = load_edges(pixel_coordinates + vec2<i32>(1i, 0i));
    let top_edges = load_edges(pixel_coordinates + vec2<i32>(0i, -1i));
    let bottom_edges = load_edges(pixel_coordinates + vec2<i32>(0i, 1i));
    var center_edges = load_edges(pixel_coordinates);
    center_edges *= vec4<f32>(left_edges.y, right_edges.x, top_edges.w, bottom_edges.z);

    let center_weight = 1.2;
    let left_weight = center_edges.x;
    let right_weight = center_edges.y;
    let top_weight = center_edges.z;
    let bottom_weight = center_edges.w;
    let top_left_weight = 0.425 * (top_weight * top_edges.x + left_weight * left_edges.z);
    let top_right_weight = 0.425 * (top_weight * top_edges.y + right_weight * right_edges.z);
    let bottom_left_weight = 0.425 * (bottom_weight * bottom_edges.x + left_weight * left_edges.w);
    let bottom_right_weight = 0.425 * (bottom_weight * bottom_edges.y + right_weight * right_edges.w);

    var sum = load_visibility(pixel_coordinates) * center_weight;
    sum += load_visibility(pixel_coordinates + vec2<i32>(-1i, 0i)) * left_weight;
    sum += load_visibility(pixel_coordinates + vec2<i32>(1i, 0i)) * right_weight;
    sum += load_visibility(pixel_coordinates + vec2<i32>(0i, -1i)) * top_weight;
    sum += load_visibility(pixel_coordinates + vec2<i32>(0i, 1i)) * bottom_weight;
    sum += load_visibility(pixel_coordinates + vec2<i32>(-1i, -1i)) * top_left_weight;
    sum += load_visibility(pixel_coordinates + vec2<i32>(1i, -1i)) * top_right_weight;
    sum += load_visibility(pixel_coordinates + vec2<i32>(-1i, 1i)) * bottom_left_weight;
    sum += load_visibility(pixel_coordinates + vec2<i32>(1i, 1i)) * bottom_right_weight;

    let sum_weight = center_weight + left_weight + right_weight + top_weight + bottom_weight +
        top_left_weight + top_right_weight + bottom_left_weight + bottom_right_weight;

    textureStore(ambient_occlusion, pixel_coordinates, vec4<f32>(sum / sum_weight, 0.0, 0.0, 0.0));
}
)";

// Fullscreen triangle multiplying the visibility over the scene (debug: the AO term alone).
const char* const kCompositeShader = R"(
@group(0) @binding(0) var ambient_occlusion: texture_2d<f32>;
@group(0) @binding(1) var<uniform> uniforms: Uniforms;
@group(0) @binding(2) var scene_depth: texture_2d<f32>;
@group(0) @binding(3) var bg_depth: texture_2d<f32>; // depth after the terrain lists only

// 1 on the sea surface (at sea level on stages with the sea): water gets no AO.
fn water_weight(pixel: vec2i, uv: vec2f) -> f32 {
    if uniforms.water.x == 0.0 {
        return 0.0;
    }
    let size = vec2i(textureDimensions(scene_depth));
    let d = textureLoad(scene_depth, clamp(pixel, vec2i(0i), size - 1i), 0i).r;
    if d <= 0.0 {
        return 0.0;
    }
    let t = uniforms.inverse_projection * vec4f(uv.x * 2.0 - 1.0, 1.0 - 2.0 * uv.y, d, 1.0);
    let world = uniforms.world_from_view * vec4f(t.xyz / t.w, 1.0);
    return 1.0 - smoothstep(25.0, 40.0, abs(world.y - uniforms.water.y));
}

fn view_z(depth: f32) -> f32 {
    let t = uniforms.inverse_projection * vec4f(0.0, 0.0, depth, 1.0);
    return t.z / t.w;
}

// 1 on actors (characters, objects): drawn in front of the terrain-only depth.
fn actor_weight(pixel: vec2i) -> f32 {
    let size = vec2i(textureDimensions(scene_depth));
    let p = clamp(pixel, vec2i(0i), size - 1i);
    let d = textureLoad(scene_depth, p, 0i).r;
    let b = textureLoad(bg_depth, p, 0i).r;
    if d <= 0.0 || d <= b {
        return 0.0;
    }
    if b <= 0.0 {
        return 1.0;
    }
    return smoothstep(4.0, 16.0, view_z(d) - view_z(b));
}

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

// Manual bilinear sample (r32float is unfilterable)
fn sample_visibility(uv: vec2f) -> f32 {
    let coordinates = uv * uniforms.size - 0.5;
    let base = floor(coordinates);
    let fraction = coordinates - base;
    let max_coordinates = vec2i(uniforms.size) - 1i;
    let p00 = clamp(vec2i(base), vec2i(0i), max_coordinates);
    let p11 = clamp(vec2i(base) + 1i, vec2i(0i), max_coordinates);
    let v00 = textureLoad(ambient_occlusion, vec2i(p00.x, p00.y), 0i).r;
    let v10 = textureLoad(ambient_occlusion, vec2i(p11.x, p00.y), 0i).r;
    let v01 = textureLoad(ambient_occlusion, vec2i(p00.x, p11.y), 0i).r;
    let v11 = textureLoad(ambient_occlusion, vec2i(p11.x, p11.y), 0i).r;
    return mix(mix(v00, v10, fraction.x), mix(v01, v11, fraction.x), fraction.y);
}

@fragment
fn fs_main(in: VertexOutput) -> @location(0) vec4f {
    let visibility = sample_visibility(in.uv);
    if uniforms.debug_view != 0u {
        return vec4f(visibility, visibility, visibility, 1.0);
    }
    // Characters and objects keep the game's toon shading untouched: their normals come from the
    // depth buffer, one per polygon, and any darkening showed the facets (squares on Link's face).
    var value = mix(1.0, visibility, uniforms.intensity);
    value = mix(value, 1.0, actor_weight(vec2i(in.position.xy)));
    value = mix(value, 1.0, water_weight(vec2i(in.position.xy), in.uv));
    return vec4f(value, value, value, 1.0);
}
)";

// --- State ---

// Mirror of the WGSL Uniforms struct.
struct AoUniforms {
    float projection[16];
    float inverse_projection[16];
    float size[2];
    float inv_size[2];
    float depth_scale[2];
    float effect_radius;
    float intensity;
    float slice_count;
    float samples_per_slice_side;
    float fade_start;
    float fade_end;
    uint32_t debug_view;
    uint32_t _pad[3];
    float world_from_view[16];
    float water[4];
};
static_assert(sizeof(AoUniforms) == 272);

struct ComputePayload {
    WGPUTextureView depth;  // frame-pooled scene depth snapshot
    WGPUTextureView depthMips[5];
    WGPUTextureView depthAll;
    WGPUTextureView aoNoisy;
    WGPUTextureView depthDifferences;
    WGPUTextureView aoTemp;
    WGPUTextureView aoFinal;
    uint32_t uniformOffset;
    uint32_t uniformSize;
    uint32_t width;
    uint32_t height;
};
static_assert(sizeof(ComputePayload) <= gfx::InlineDrawPayloadSize);
static_assert(std::is_trivially_copyable_v<ComputePayload>);

struct CompositePayload {
    WGPUTextureView aoFinal;
    WGPUTextureView sceneDepth;  // frame-pooled
    WGPUTextureView bgDepth;     // frame-pooled (the scene depth when unavailable)
    uint32_t uniformOffset;
    uint32_t uniformSize;
    uint32_t debug;
};
static_assert(sizeof(CompositePayload) <= gfx::InlineDrawPayloadSize);

struct Targets {
    uint32_t width = 0;
    uint32_t height = 0;
    wgpu::Texture depth;
    wgpu::TextureView depthMips[5];
    wgpu::TextureView depthAll;
    wgpu::Texture aoNoisy;
    wgpu::TextureView aoNoisyView;
    wgpu::Texture depthDifferences;
    wgpu::TextureView depthDifferencesView;
    wgpu::Texture aoTemp;
    wgpu::TextureView aoTempView;
    wgpu::Texture aoFinal;
    wgpu::TextureView aoFinalView;
};

struct Retired {
    Targets targets;
    int framesLeft = 0;
};

struct State {
    bool initialized = false;
    bool failed = false;
    wgpu::Device device;
    wgpu::ComputePipeline preprocess, mip4, gtao, denoise;
    WGPUBindGroupLayout preprocessLayout = nullptr, mip4Layout = nullptr, gtaoLayout = nullptr,
                        denoiseLayout = nullptr;
    wgpu::Texture hilbert;
    wgpu::TextureView hilbertView;
    gfx::EncoderTaskId computeTask = gfx::InvalidEncoderTask;
    gfx::DrawTypeId drawType = gfx::InvalidDrawType;
    Targets targets;
    std::vector<Retired> retired;
    // Render worker only.
    uint64_t compositeKey = 0;
    wgpu::RenderPipeline composite, compositeDebug;
    WGPUBindGroupLayout compositeLayout = nullptr, compositeDebugLayout = nullptr;
};

// Never destroyed: the wgpu objects must not be released after Aurora shuts the device down.
State& g = *new State;

wgpu::ShaderModule make_module(const char* label, const char* body) {
    const std::string source = std::string(kUniforms) + body;
    wgpu::ShaderSourceWGSL wgsl;
    wgsl.code = source.c_str();
    wgpu::ShaderModuleDescriptor desc;
    desc.nextInChain = &wgsl;
    desc.label = label;
    return g.device.CreateShaderModule(&desc);
}

bool make_compute(const char* label, const wgpu::ShaderModule& module, const char* entry,
                  wgpu::ComputePipeline& out, WGPUBindGroupLayout& outLayout) {
    wgpu::ComputePipelineDescriptor desc;
    desc.label = label;
    desc.compute.module = module;
    desc.compute.entryPoint = entry;
    out = g.device.CreateComputePipeline(&desc);
    if (!out) {
        return false;
    }
    outLayout = wgpuComputePipelineGetBindGroupLayout(out.Get(), 0);
    return outLayout != nullptr;
}

// Hilbert curve index LUT for the R2 noise sequence (Bevy's generate_hilbert_index_lut).
uint16_t hilbert_index(uint16_t x, uint16_t y) {
    uint16_t index = 0;
    for (uint16_t level = 32; level > 0; level /= 2) {
        const uint16_t rx = (x & level) > 0 ? 1 : 0;
        const uint16_t ry = (y & level) > 0 ? 1 : 0;
        index += level * level * ((3 * rx) ^ ry);
        if (ry == 0) {
            if (rx == 1) {
                x = 63 - x;
                y = 63 - y;
            }
            std::swap(x, y);
        }
    }
    return index;
}

void encoder_task(const gfx::EncoderTaskContext& ctx, const wgpu::CommandEncoder& cmd, const void* payload,
                  size_t payloadSize, void*);
void composite_draw(const gfx::DrawContext& ctx, const wgpu::RenderPassEncoder& pass, const void* payload,
                    size_t payloadSize, void*);

bool init() {
    g.initialized = true;
    if (!gfx::uses_reversed_z()) {
        std::fprintf(stderr, "[pc] ambient occlusion: needs Aurora's reversed Z, disabled\n");
        return false;
    }
    g.device = gfx::device();
    if (!g.device) {
        return false;
    }
    const auto preprocess = make_module("AO preprocess depth", kPreprocessShader);
    const auto gtao = make_module("AO gtao", kGtaoShader);
    const auto denoise = make_module("AO denoise", kDenoiseShader);
    if (!make_compute("AO preprocess depth", preprocess, "preprocess_depth", g.preprocess, g.preprocessLayout) ||
        !make_compute("AO downsample mip4", preprocess, "downsample_mip4", g.mip4, g.mip4Layout) ||
        !make_compute("AO gtao", gtao, "gtao", g.gtao, g.gtaoLayout) ||
        !make_compute("AO denoise", denoise, "spatial_denoise", g.denoise, g.denoiseLayout)) {
        std::fprintf(stderr, "[pc] ambient occlusion: compute pipelines failed, disabled\n");
        return false;
    }

    wgpu::TextureDescriptor texDesc;
    texDesc.label = "AO hilbert LUT";
    texDesc.usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst;
    texDesc.size = {64, 64, 1};
    texDesc.format = wgpu::TextureFormat::R16Uint;
    g.hilbert = g.device.CreateTexture(&texDesc);
    if (!g.hilbert) {
        return false;
    }
    g.hilbertView = g.hilbert.CreateView();
    static uint16_t lut[64 * 64];
    for (uint16_t y = 0; y < 64; ++y) {
        for (uint16_t x = 0; x < 64; ++x) {
            lut[y * 64 + x] = hilbert_index(x, y);
        }
    }
    wgpu::TexelCopyTextureInfo dst;
    dst.texture = g.hilbert;
    wgpu::TexelCopyBufferLayout layout;
    layout.bytesPerRow = 64 * 2;
    layout.rowsPerImage = 64;
    const wgpu::Extent3D extent{64, 64, 1};
    gfx::queue().WriteTexture(&dst, lut, sizeof(lut), &layout, &extent);

    gfx::EncoderTaskDescriptor taskDesc;
    taskDesc.label = "AO chain";
    taskDesc.callback = encoder_task;
    g.computeTask = gfx::register_encoder_task_type(taskDesc);
    gfx::DrawTypeDescriptor drawDesc;
    drawDesc.label = "AO composite";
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
    auto create = [&](const char* label, wgpu::TextureFormat format, uint32_t mips) {
        wgpu::TextureDescriptor desc;
        desc.label = label;
        desc.usage = wgpu::TextureUsage::StorageBinding | wgpu::TextureUsage::TextureBinding;
        desc.size = {width, height, 1};
        desc.format = format;
        desc.mipLevelCount = mips;
        return g.device.CreateTexture(&desc);
    };
    Targets t;
    t.depth = create("AO preprocessed depth", wgpu::TextureFormat::R32Float, 5);
    t.aoNoisy = create("AO noisy", wgpu::TextureFormat::R32Float, 1);
    t.depthDifferences = create("AO depth differences", wgpu::TextureFormat::R32Uint, 1);
    t.aoTemp = create("AO denoise temp", wgpu::TextureFormat::R32Float, 1);
    t.aoFinal = create("AO final", wgpu::TextureFormat::R32Float, 1);
    if (!t.depth || !t.aoNoisy || !t.depthDifferences || !t.aoTemp || !t.aoFinal) {
        return false;
    }
    for (uint32_t mip = 0; mip < 5; ++mip) {
        wgpu::TextureViewDescriptor viewDesc;
        viewDesc.baseMipLevel = mip;
        viewDesc.mipLevelCount = 1;
        t.depthMips[mip] = t.depth.CreateView(&viewDesc);
    }
    t.depthAll = t.depth.CreateView();
    t.aoNoisyView = t.aoNoisy.CreateView();
    t.depthDifferencesView = t.depthDifferences.CreateView();
    t.aoTempView = t.aoTemp.CreateView();
    t.aoFinalView = t.aoFinal.CreateView();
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

// Render worker: the AO chain, between two EFB passes.
void encoder_task(const gfx::EncoderTaskContext& ctx, const wgpu::CommandEncoder& cmd, const void* payload,
                  size_t payloadSize, void*) {
    if (payloadSize != sizeof(ComputePayload)) {
        return;
    }
    ComputePayload d;
    std::memcpy(&d, payload, sizeof(d));
    const auto& u = ctx.uniformBuffer;
    WGPUBindGroup groups[5] = {
        make_bind_group(ctx.device, g.preprocessLayout,
                        {texture_entry(0, d.depth), texture_entry(1, d.depthMips[0]), texture_entry(2, d.depthMips[1]),
                         texture_entry(3, d.depthMips[2]), texture_entry(4, d.depthMips[3]),
                         uniform_entry(5, u, d.uniformOffset, d.uniformSize)}),
        make_bind_group(ctx.device, g.mip4Layout, {texture_entry(6, d.depthMips[3]), texture_entry(7, d.depthMips[4])}),
        make_bind_group(ctx.device, g.gtaoLayout,
                        {texture_entry(0, d.depthAll), texture_entry(1, g.hilbertView.Get()),
                         texture_entry(2, d.aoNoisy), texture_entry(3, d.depthDifferences),
                         uniform_entry(4, u, d.uniformOffset, d.uniformSize)}),
        make_bind_group(ctx.device, g.denoiseLayout,
                        {texture_entry(0, d.aoNoisy), texture_entry(1, d.depthDifferences),
                         texture_entry(2, d.aoTemp), uniform_entry(3, u, d.uniformOffset, d.uniformSize)}),
        make_bind_group(ctx.device, g.denoiseLayout,
                        {texture_entry(0, d.aoTemp), texture_entry(1, d.depthDifferences),
                         texture_entry(2, d.aoFinal), uniform_entry(3, u, d.uniformOffset, d.uniformSize)}),
    };
    const bool ok = groups[0] && groups[1] && groups[2] && groups[3] && groups[4];
    if (ok) {
        wgpu::ComputePassDescriptor passDesc;
        passDesc.label = "AO chain";
        wgpu::ComputePassEncoder pass = cmd.BeginComputePass(&passDesc);
        WGPUComputePassEncoder p = pass.Get();
        // A preprocess workgroup covers 16x16 MIP 0 texels.
        pass.SetPipeline(g.preprocess);
        wgpuComputePassEncoderSetBindGroup(p, 0, groups[0], 0, nullptr);
        pass.DispatchWorkgroups(div_ceil(d.width, 16), div_ceil(d.height, 16), 1);
        pass.SetPipeline(g.mip4);
        wgpuComputePassEncoderSetBindGroup(p, 0, groups[1], 0, nullptr);
        pass.DispatchWorkgroups(div_ceil(std::max(d.width >> 4, 1u), 8), div_ceil(std::max(d.height >> 4, 1u), 8), 1);
        pass.SetPipeline(g.gtao);
        wgpuComputePassEncoderSetBindGroup(p, 0, groups[2], 0, nullptr);
        pass.DispatchWorkgroups(div_ceil(d.width, 8), div_ceil(d.height, 8), 1);
        // Two denoise passes: without TAA a single 3x3 pass leaves visible grain (XeGTAO's "soft").
        pass.SetPipeline(g.denoise);
        wgpuComputePassEncoderSetBindGroup(p, 0, groups[3], 0, nullptr);
        pass.DispatchWorkgroups(div_ceil(d.width, 8), div_ceil(d.height, 8), 1);
        wgpuComputePassEncoderSetBindGroup(p, 0, groups[4], 0, nullptr);
        pass.DispatchWorkgroups(div_ceil(d.width, 8), div_ceil(d.height, 8), 1);
        pass.End();
    }
    for (WGPUBindGroup group : groups) {
        if (group != nullptr) {
            wgpuBindGroupRelease(group);
        }
    }
}

bool make_composite(const gfx::RenderTargetLayout& layout, bool blend, wgpu::RenderPipeline& out,
                    WGPUBindGroupLayout& outLayout) {
    const auto module = make_module("AO composite", kCompositeShader);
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
    desc.label = blend ? "AO composite" : "AO composite (debug)";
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

// Render worker: inside the EFB pass that follows the AO chain.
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
                                          {texture_entry(0, d.aoFinal),
                                           uniform_entry(1, ctx.uniformBuffer, d.uniformOffset, d.uniformSize),
                                           texture_entry(2, d.sceneDepth), texture_entry(3, d.bgDepth)});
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

// XeGTAO presets: slices x samples per slice side.
void quality_counts(int quality, float& slices, float& samples) {
    switch (quality) {
    case 0:
    case 1:
        slices = 2.0f;
        samples = 2.0f;
        break;
    case 3:
        slices = 9.0f;
        samples = 3.0f;
        break;
    default:
        slices = 3.0f;
        samples = 3.0f;
        break;
    }
}

// Column-major copy of a row-major 4x4.
void store_column_major(const float m[4][4], float out[16]) {
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r < 4; ++r) {
            out[c * 4 + r] = m[r][c];
        }
    }
}

}  // namespace

void pc_hd_ao_apply(const view_class* view) {
    for (auto it = g.retired.begin(); it != g.retired.end();) {
        it = --it->framesLeft <= 0 ? g.retired.erase(it) : it + 1;
    }
    const PcAoOptions opt = pc_display_ao_options();
    if (!opt.enabled || g.failed || view == nullptr) {
        return;
    }

    // Built from the GXSetProjection values: GX clip z in [-w, 0] -> WebGPU [0, w], reversed.
    const auto& p = view->mProjMtx;
    if (p[3][2] != -1.0f || p[0][0] == 0.0f || p[1][1] == 0.0f || p[2][3] == 0.0f || !(view->mFar > view->mNear)) {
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
    resolveDesc.color = false;
    resolveDesc.depth = true;
    gfx::ResolvedTargets resolved;
    if (!gfx::resolve_pass(resolveDesc, resolved) || !resolved.depth) {
        std::fprintf(stderr, "[pc] ambient occlusion: no depth snapshot, disabled\n");
        g.failed = true;
        return;
    }
    // At the window's resolution (half of it on low), whatever the render scale.
    const float divisor = (opt.quality <= 0 ? 2.0f : 1.0f) * pc_display_render_scale();
    const uint32_t width = (uint32_t)((float)resolved.width / divisor);
    const uint32_t height = (uint32_t)((float)resolved.height / divisor);
    if (width < 32 || height < 32 || !ensure_targets(width, height)) {
        return;
    }

    const float e = -p[2][2];
    const float f = -p[2][3];
    float proj[4][4] = {};
    proj[0][0] = p[0][0];
    proj[0][2] = p[0][2];
    proj[1][1] = p[1][1];
    proj[1][2] = p[1][2];
    proj[2][2] = e;
    proj[2][3] = f;
    proj[3][2] = -1.0f;
    float inv[4][4] = {};
    inv[0][0] = 1.0f / p[0][0];
    inv[0][3] = p[0][2] / p[0][0];
    inv[1][1] = 1.0f / p[1][1];
    inv[1][3] = p[1][2] / p[1][1];
    inv[2][3] = -1.0f;
    inv[3][2] = 1.0f / f;
    inv[3][3] = e / f;

    AoUniforms u{};
    store_column_major(proj, u.projection);
    store_column_major(inv, u.inverse_projection);
    u.size[0] = (float)width;
    u.size[1] = (float)height;
    u.inv_size[0] = 1.0f / u.size[0];
    u.inv_size[1] = 1.0f / u.size[1];
    u.depth_scale[0] = (float)resolved.width / u.size[0];
    u.depth_scale[1] = (float)resolved.height / u.size[1];
    u.effect_radius = opt.radius;
    u.intensity = opt.intensity;
    quality_counts(opt.quality, u.slice_count, u.samples_per_slice_side);
    u.fade_start = opt.radius * 40.0f;
    u.fade_end = opt.radius * 120.0f;
    u.debug_view = opt.debug != 0 ? 1u : 0u;
    float invView[4][4] = {};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 4; ++c) {
            invView[r][c] = view->mInvViewMtx[r][c];
        }
    }
    invView[3][3] = 1.0f;
    store_column_major(invView, u.world_from_view);
    u.water[0] = pc_hd_water_level(view, &u.water[1]) ? 1.0f : 0.0f;
    const gfx::Range range = gfx::push_uniform(reinterpret_cast<const uint8_t*>(&u), sizeof(u));
    if (range.size == 0) {
        return;
    }

    ComputePayload cp{};
    cp.depth = resolved.depth.Get();
    for (int i = 0; i < 5; ++i) {
        cp.depthMips[i] = g.targets.depthMips[i].Get();
    }
    cp.depthAll = g.targets.depthAll.Get();
    cp.aoNoisy = g.targets.aoNoisyView.Get();
    cp.depthDifferences = g.targets.depthDifferencesView.Get();
    cp.aoTemp = g.targets.aoTempView.Get();
    cp.aoFinal = g.targets.aoFinalView.Get();
    cp.uniformOffset = range.offset;
    cp.uniformSize = range.size;
    cp.width = width;
    cp.height = height;
    if (!gfx::push_encoder_task(g.computeTask, &cp, sizeof(cp))) {
        return;
    }
    WGPUTextureView bgDepth = static_cast<WGPUTextureView>(pc_hd_bg_depth_view());
    if (bgDepth == nullptr) {
        bgDepth = resolved.depth.Get();
    }
    const CompositePayload dp{g.targets.aoFinalView.Get(), resolved.depth.Get(), bgDepth,
                              range.offset, range.size, u.debug_view};
    gfx::push_custom_draw(g.drawType, &dp, sizeof(dp));
}
